from __future__ import annotations

import json
import logging
import uuid
from datetime import datetime, timedelta, timezone

import azure.functions as func

from shared.alert_service import build_alert
from shared.blob_repository import AzureBlobRepository
from shared.config import AppConfig
from shared.status_service import StatusService
from shared.table_repository import AzureTableRepository
from shared.time_utils import utc_iso_to_local_date
from shared.twin_service import TwinService, build_desired_properties_from_cat_profiles


TRAY_INDEX_BY_CAT_ID = {
    "cat_a": 0,
    "cat_b": 1,
}


def _services(require_secrets: bool = True) -> tuple[AppConfig, AzureTableRepository, AzureBlobRepository, StatusService]:
    config = AppConfig.from_env(require_secrets=require_secrets)
    table = AzureTableRepository.from_config(config)
    blob = AzureBlobRepository.from_config(config)
    return config, table, blob, StatusService(table, blob, config)


def _json_response(data, status_code: int = 200) -> func.HttpResponse:
    return func.HttpResponse(
        json.dumps(data, ensure_ascii=False, indent=2, sort_keys=True),
        status_code=status_code,
        mimetype="application/json",
    )


def process_iothub_feeding_event(events: list[func.EventHubEvent]):
    config, table, blob, service = _services()
    table.create_tables_if_missing()
    blob.create_containers_if_missing()
    for event in events:
        try:
            body = event.get_body()
            result = service.process_raw_message(body)
            logging.info(
                "IoT message processed status=%s eventId=%s duplicate=%s localDate=%s",
                result.status,
                result.event_id,
                result.duplicate,
                result.local_date,
            )
        except Exception as exc:
            logging.exception("Processing error")
            date = datetime.now(timezone.utc).date().isoformat()
            table.insert_alert(build_alert("processing_error", date, f"Processing error: {exc}", suffix="processing-error"))


def check_daily_feeding_status(timer: func.TimerRequest):
    config, table, blob, service = _services()
    table.create_tables_if_missing()
    blob.create_containers_if_missing()
    local_date = utc_iso_to_local_date(datetime.now(timezone.utc).isoformat(), config.local_timezone)
    service.ensure_daily_status_for_date(local_date)
    logging.info("Daily feeding status checked for %s", local_date)


def get_current_status(req: func.HttpRequest) -> func.HttpResponse:
    _, table, _, _ = _services()
    rows = [{k: v for k, v in item.items() if k not in {"PartitionKey", "RowKey", "etag", "Timestamp"}} for item in table.list_current_status()]
    return _json_response(sorted(rows, key=lambda row: row["catId"]))


def get_daily_summary(req: func.HttpRequest) -> func.HttpResponse:
    date = req.params.get("date")
    if not date:
        return _json_response({"error": "date=YYYY-MM-DD is required"}, 400)
    _, table, _, _ = _services()
    rows = [{k: v for k, v in item.items() if k not in {"PartitionKey", "RowKey", "etag", "Timestamp"}} for item in table.list_daily_summary(date)]
    return _json_response(sorted(rows, key=lambda row: row["catId"]))


def get_recent_feedings(req: func.HttpRequest) -> func.HttpResponse:
    date = req.params.get("date")
    if not date:
        return _json_response({"error": "date=YYYY-MM-DD is required"}, 400)
    _, table, _, _ = _services()
    rows = [{k: v for k, v in item.items() if k not in {"PartitionKey", "RowKey", "etag", "Timestamp"}} for item in table.get_feeding_events_for_date(date)]
    return _json_response(sorted(rows, key=lambda row: row.get("feedingEndTimestamp", 0)))


def get_alerts(req: func.HttpRequest) -> func.HttpResponse:
    date = req.params.get("date")
    if not date:
        return _json_response({"error": "date=YYYY-MM-DD is required"}, 400)
    _, table, _, _ = _services()
    rows = [{k: v for k, v in item.items() if k not in {"PartitionKey", "RowKey", "etag", "Timestamp"}} for item in table.list_alerts(date)]
    return _json_response(sorted(rows, key=lambda row: row["createdAtUtc"], reverse=True))


def get_device_config_status(req: func.HttpRequest) -> func.HttpResponse:
    config = AppConfig.from_env()
    status = TwinService(config).compare_desired_reported_config_version(config.iot_hub_device_id)
    if not status["inSync"]:
        _, table, _, _ = _services()
        date = datetime.now(timezone.utc).date().isoformat()
        table.insert_alert(
            build_alert(
                "device_config_out_of_sync",
                date,
                f"Device config out of sync: desired={status['desiredConfigVersion']} reported={status['reportedConfigVersionApplied']}.",
                suffix="device-config-out-of-sync",
            )
        )
    return _json_response(status)


def get_frontend_data(req: func.HttpRequest) -> func.HttpResponse:
    partition = req.params.get("partition")
    if not partition:
        return _json_response({"error": "partition is required"}, 400)
    _, table, _, _ = _services()
    rows = [
        {k: v for k, v in item.items() if k not in {"etag", "Timestamp"}}
        for item in table.list_frontend_data(partition)
    ]
    return _json_response(sorted(rows, key=lambda row: row.get("RowKey", "")))


def update_cat_rfid(req: func.HttpRequest) -> func.HttpResponse:
    cat_id = req.route_params.get("catId")
    body = req.get_json()
    new_uid = body.get("newCatUID")
    effective = body.get("effectiveTimeUtc") or datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")
    if not new_uid:
        return _json_response({"error": "newCatUID is required"}, 400)
    config, table, _, _ = _services()
    result = table.update_rfid_mapping(cat_id, new_uid, effective)
    desired = build_desired_properties_from_cat_profiles(table.list_active_cats(), config)
    try:
        TwinService(config).update_device_twin(config.iot_hub_device_id, desired)
        result["deviceTwinUpdateStatus"] = "updated"
    except Exception as exc:
        logging.exception("Device twin update failed")
        result["deviceTwinUpdateStatus"] = f"failed: {exc}"
    return _json_response(result)


def start_rfid_rebind_scan(req: func.HttpRequest) -> func.HttpResponse:
    cat_id = req.route_params.get("catId")
    try:
        body = req.get_json()
    except ValueError:
        body = {}
    timeout_sec = int(body.get("timeoutSec", 120))
    if timeout_sec <= 0:
        return _json_response({"error": "timeoutSec must be greater than 0"}, 400)

    config, table, _, _ = _services()
    table.create_tables_if_missing()
    cat = table.get_cat_profile(cat_id)
    if not cat:
        return _json_response({"error": f"Unknown catId: {cat_id}"}, 404)
    if cat_id not in TRAY_INDEX_BY_CAT_ID:
        return _json_response({"error": f"No tray mapping configured for catId: {cat_id}"}, 400)

    now = datetime.now(timezone.utc).replace(microsecond=0)
    created_at = now.isoformat().replace("+00:00", "Z")
    expires_at = (now + timedelta(seconds=timeout_sec)).isoformat().replace("+00:00", "Z")
    operation_id = body.get("operationId") or f"rfid-op-{now.strftime('%Y%m%d%H%M%S')}-{uuid.uuid4().hex[:8]}"
    command = {
        "action": "start_scan",
        "operationId": operation_id,
        "trayIndex": TRAY_INDEX_BY_CAT_ID[cat_id],
        "timeoutSec": timeout_sec,
    }
    operation = {
        "PartitionKey": "RFID_REBIND",
        "RowKey": operation_id,
        "operationId": operation_id,
        "operationType": "rebind_rfid",
        "status": "created",
        "targetCatId": cat_id,
        "targetCatName": cat["catName"],
        "oldCatUID": cat.get("currentCatUID", ""),
        "trayIndex": TRAY_INDEX_BY_CAT_ID[cat_id],
        "timeoutSec": timeout_sec,
        "createdAtUtc": created_at,
        "updatedAtUtc": created_at,
        "expiresAtUtc": expires_at,
    }
    table.upsert_rfid_operation(operation)

    try:
        TwinService(config).send_c2d_message(config.iot_hub_device_id, command)
        operation = table.update_rfid_operation(
            operation_id,
            {
                "status": "command_sent",
                "commandJson": json.dumps(command, sort_keys=True),
                "commandSentAtUtc": datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z"),
            },
        )
        c2d_status = "sent"
    except Exception as exc:
        logging.exception("RFID scan C2D command failed")
        operation = table.update_rfid_operation(operation_id, {"status": "failed", "failureReason": f"C2D send failed: {exc}"})
        c2d_status = f"failed: {exc}"

    return _json_response(
        {
            "operationId": operation_id,
            "targetCatId": cat_id,
            "targetCatName": cat["catName"],
            "oldCatUID": cat.get("currentCatUID", ""),
            "trayIndex": TRAY_INDEX_BY_CAT_ID[cat_id],
            "timeoutSec": timeout_sec,
            "expiresAtUtc": expires_at,
            "status": operation["status"],
            "c2dStatus": c2d_status,
            "command": command,
        },
        202 if c2d_status == "sent" else 502,
    )


def sync_device_twin_config(req: func.HttpRequest) -> func.HttpResponse:
    config, table, _, _ = _services()
    desired = build_desired_properties_from_cat_profiles(table.list_active_cats(), config)
    TwinService(config).update_device_twin(config.iot_hub_device_id, desired)
    return _json_response({"deviceId": config.iot_hub_device_id, "configVersion": desired["configVersion"], "desired": desired})
