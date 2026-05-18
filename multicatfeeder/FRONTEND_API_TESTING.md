# Smart Multi-Cat Feeder Backend API

This document is for frontend testing only.

Do not commit this file to a public repository because it contains an Azure Function key.

## Base URL

```text
https://multicatfeeder-func-24417624.azurewebsites.net
```

## Function Key

```text
YOUR_FUNCTION_KEY
```

Frontend should pass the key as the `code` query parameter.

Example:

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/frontend-data?partition=current-status&code=YOUR_FUNCTION_KEY
```

## Recommended Frontend APIs

Use `GET /api/frontend-data` for read-only page data.

```text
GET /api/frontend-data
```

It reads from the backend summary table `FrontendData`.

The frontend only needs to change the `partition` query parameter.

Use `POST /api/cats/{catId}/rfid/rebind-scan` when the user clicks `Rebind RFID` for a selected cat.

Use `GET /api/analytics/range` for the analytics page when the user selects today, this week, this month, or a custom date range.

Use `POST /api/alert-subscriptions` when a user enters an email address to receive Medium and High health alert notifications.

Use `GET /api/device-config-status` for feeder online/offline display. This endpoint reads IoT Hub Device Twin metadata, so it is a better online signal than `current-status.updatedAtUtc`.

## Interface Table

| Frontend purpose | Method | URL | Meaning |
|---|---|---|---|
| Current cat status | GET | `/api/frontend-data?partition=current-status&code=<KEY>` | Returns latest CatA / CatB status, including latest completed feeding time, today's intake, and daily status. |
| Daily summary by date | GET | `/api/frontend-data?partition=daily-summary_YYYY-MM-DD&code=<KEY>` | Returns one row per cat for the selected local date, including total intake, feeding count, target grams, and daily status. |
| Feeding events by date | GET | `/api/frontend-data?partition=recent-feedings_YYYY-MM-DD&code=<KEY>` | Returns completed feeding records for the selected local date. |
| Analytics by date range | GET | `/api/analytics/range?startDate=YYYY-MM-DD&endDate=YYYY-MM-DD&code=<KEY>` | Returns per-cat totals, per-cat feeding counts, daily trend rows, feeding records, and overall totals for the selected local date range. |
| Latest alerts | GET | `/api/frontend-data?partition=alerts_latest&code=<KEY>` | Returns latest open backend alerts, such as very low intake, over target, unknown RFID, or invalid payload. |
| Alert email subscription status | GET | `/api/alert-subscriptions?code=<KEY>` or `/api/alert-subscriptions?email=user@example.com&code=<KEY>` | Returns masked active subscribers, subscriber count, or a single email's subscription status. |
| Toggle alert email subscription | POST | `/api/alert-subscriptions?code=<KEY>` | Body: `{ "email": "user@example.com", "action": "toggle" }`. Subscribes if inactive, unsubscribes if active. |
| Device online/config status | GET | `/api/device-config-status?code=<KEY>` | Returns IoT Hub connection status, `online`, last device activity time, and Device Twin config sync status. |
| Start RFID rebind scan | POST | `/api/cats/{catId}/rfid/rebind-scan?code=<KEY>` | Starts a 2-minute ESP32 RFID scan for the selected cat. Backend sends C2D `start_scan` to the feeder. |

## Ready-To-Use URLs

### Current Status

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/frontend-data?partition=current-status&code=YOUR_FUNCTION_KEY
```

### Daily Summary

Replace the date as needed.

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/frontend-data?partition=daily-summary_2026-05-13&code=YOUR_FUNCTION_KEY
```

### Recent Feedings

Replace the date as needed.

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/frontend-data?partition=recent-feedings_2026-05-13&code=YOUR_FUNCTION_KEY
```

### Analytics Range

Replace `startDate` and `endDate` as needed. Dates use the feeder local date.

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/analytics/range?startDate=2026-05-11&endDate=2026-05-17&code=YOUR_FUNCTION_KEY
```

### Latest Alerts

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/frontend-data?partition=alerts_latest&code=YOUR_FUNCTION_KEY
```

### Alert Email Subscriptions

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/alert-subscriptions?code=YOUR_FUNCTION_KEY
```

### Device Online / Config Status

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/device-config-status?code=YOUR_FUNCTION_KEY
```

### Start RFID Rebind Scan

Replace `cat_a` with `cat_b` as needed.

```text
https://multicatfeeder-func-24417624.azurewebsites.net/api/cats/cat_a/rfid/rebind-scan?code=YOUR_FUNCTION_KEY
```

## JavaScript Fetch Examples

### Shared Helper

```js
const BASE_URL = "https://multicatfeeder-func-24417624.azurewebsites.net";
const FUNCTION_KEY = "YOUR_FUNCTION_KEY";

async function fetchFrontendData(partition) {
  const url = new URL(`${BASE_URL}/api/frontend-data`);
  url.searchParams.set("partition", partition);
  url.searchParams.set("code", FUNCTION_KEY);

  const response = await fetch(url.toString());

  if (!response.ok) {
    throw new Error(`Backend API failed: ${response.status}`);
  }

  return response.json();
}
```

### Analytics Range Helper

```js
async function fetchAnalyticsRange(startDate, endDate) {
  const url = new URL(`${BASE_URL}/api/analytics/range`);
  url.searchParams.set("startDate", startDate);
  url.searchParams.set("endDate", endDate);
  url.searchParams.set("code", FUNCTION_KEY);

  const response = await fetch(url.toString());

  if (!response.ok) {
    throw new Error(`Analytics API failed: ${response.status}`);
  }

  return response.json();
}
```

### Device Online Status Helper

```js
async function fetchDeviceConfigStatus() {
  const url = new URL(`${BASE_URL}/api/device-config-status`);
  url.searchParams.set("code", FUNCTION_KEY);

  const response = await fetch(url.toString());

  if (!response.ok) {
    throw new Error(`Device status failed: ${response.status}`);
  }

  return response.json();
}
```

### Start RFID Rebind Scan Helper

```js
async function startRfidRebindScan(backendCatId, timeoutSec = 120) {
  const url = new URL(
    `${BASE_URL}/api/cats/${encodeURIComponent(backendCatId)}/rfid/rebind-scan`
  );
  url.searchParams.set("code", FUNCTION_KEY);

  const response = await fetch(url.toString(), {
    method: "POST",
    headers: {
      "Content-Type": "application/json"
    },
    body: JSON.stringify({
      timeoutSec
    })
  });

  const data = await response.json();

  if (!response.ok) {
    throw new Error(data.error || `RFID rebind scan failed: ${response.status}`);
  }

  return data;
}
```

### Get Current Cat Status

```js
const currentStatus = await fetchFrontendData("current-status");
console.log(currentStatus);
```

### Get Daily Summary

```js
const selectedDate = "2026-05-13";
const dailySummary = await fetchFrontendData(`daily-summary_${selectedDate}`);
console.log(dailySummary);
```

### Get Recent Feedings

```js
const selectedDate = "2026-05-13";
const recentFeedings = await fetchFrontendData(`recent-feedings_${selectedDate}`);
console.log(recentFeedings);
```

### Get Latest Alerts

```js
const alerts = await fetchFrontendData("alerts_latest");
console.log(alerts);
```

### Toggle Alert Email Subscription

```js
async function toggleAlertEmailSubscription(email) {
  const url = new URL(`${BASE_URL}/api/alert-subscriptions`);
  url.searchParams.set("code", FUNCTION_KEY);

  const response = await fetch(url.toString(), {
    method: "POST",
    headers: {
      "Content-Type": "application/json"
    },
    body: JSON.stringify({ email, action: "toggle" })
  });

  if (!response.ok) {
    throw new Error(`Subscription failed: ${response.status}`);
  }

  return response.json();
}
```

### Get Device Online Status

```js
const deviceStatus = await fetchDeviceConfigStatus();
console.log(deviceStatus.online, deviceStatus.connectionState);
```

### Start RFID Rebind Scan

```js
const result = await startRfidRebindScan("cat_a", 120);
console.log(result.operationId);
```

## PowerShell Test Examples

### Test Current Status

```powershell
$base = "https://multicatfeeder-func-24417624.azurewebsites.net"
$key = "YOUR_FUNCTION_KEY"
Invoke-RestMethod "$base/api/frontend-data?partition=current-status&code=$key"
```

### Test Start RFID Rebind Scan

This will send a real C2D `start_scan` command to the ESP32 if the backend can reach IoT Hub.

```powershell
$base = "https://multicatfeeder-func-24417624.azurewebsites.net"
$key = "YOUR_FUNCTION_KEY"
$body = @{ timeoutSec = 120 } | ConvertTo-Json
Invoke-RestMethod `
  -Method Post `
  -Uri "$base/api/cats/cat_a/rfid/rebind-scan?code=$key" `
  -ContentType "application/json" `
  -Body $body
```

### Test Device Online Status

```powershell
$base = "https://multicatfeeder-func-24417624.azurewebsites.net"
$key = "YOUR_FUNCTION_KEY"
Invoke-RestMethod "$base/api/device-config-status?code=$key"
```

## Current Status Response Example

```json
[
  {
    "PartitionKey": "current-status",
    "RowKey": "cat_a",
    "catId": "cat_a",
    "catName": "CatA",
    "currentCatUID": "B9BD18C9",
    "dataType": "current-status",
    "date": "",
    "lastFeedingCompletedTimeUtc": "2026-05-13T07:57:27Z",
    "lastIntakeGrams": 15.1,
    "targetDailyGrams": 60.0,
    "todayIntakeGrams": 51.7,
    "todayStatus": "under_target",
    "updatedAtUtc": "2026-05-14T09:41:09Z",
    "payloadJson": "{\"catId\": \"cat_a\", \"catName\": \"CatA\"}"
  },
  {
    "PartitionKey": "current-status",
    "RowKey": "cat_b",
    "catId": "cat_b",
    "catName": "CatB",
    "currentCatUID": "0420D6BAFD1691",
    "dataType": "current-status",
    "date": "",
    "lastFeedingCompletedTimeUtc": "2026-05-13T07:58:23Z",
    "lastIntakeGrams": 9.0,
    "targetDailyGrams": 60.0,
    "todayIntakeGrams": 347.4,
    "todayStatus": "over_target",
    "updatedAtUtc": "2026-05-14T09:41:09Z",
    "payloadJson": "{\"catId\": \"cat_b\", \"catName\": \"CatB\"}"
  }
]
```

## Start RFID Rebind Scan Response Example

```json
{
  "operationId": "rfid-op-20260516083000-ab12cd34",
  "targetCatId": "cat_a",
  "targetCatName": "CatA",
  "oldCatUID": "B9BD18C9",
  "trayIndex": 0,
  "timeoutSec": 120,
  "expiresAtUtc": "2026-05-16T08:32:00Z",
  "status": "command_sent",
  "c2dStatus": "sent",
  "command": {
    "action": "start_scan",
    "operationId": "rfid-op-20260516083000-ab12cd34",
    "trayIndex": 0,
    "timeoutSec": 120
  }
}
```

## Device Online / Config Status Response Example

```json
{
  "connectionState": "Connected",
  "desiredConfigVersion": 1,
  "deviceId": "feeder-esp32-01",
  "deviceStatus": "enabled",
  "inSync": true,
  "knownCats": {
    "cat_a": "B9BD18C9",
    "cat_b": "0420D6BAFD1691"
  },
  "lastActivityTimeUtc": "2026-05-16T09:24:54.4491345Z",
  "lastSyncTime": "2026-05-16T09:10:00Z",
  "online": true,
  "onlineCheckedAtUtc": "2026-05-16T09:30:00Z",
  "reportedConfigVersionApplied": 1
}
```

After this response, frontend should show a waiting/scanning state. The RFID value will not change immediately. It changes after:

1. ESP32 receives C2D `start_scan`.
2. ESP32 scans the new RFID tag.
3. ESP32 sends D2C telemetry:

```json
{
  "deviceId": "feeder-esp32-01",
  "event": "tag_scanned",
  "operationId": "rfid-op-20260516083000-ab12cd34",
  "uid": "NEW_UID",
  "timestamp": 1778918400
}
```

4. Backend processes `tag_scanned`.
5. Backend updates `currentCatUID` and pushes Device Twin desired config.
6. Frontend reloads `current-status`.

## Important Fields

| Field | Meaning |
|---|---|
| `PartitionKey` | Backend data group, for example `current-status`. |
| `RowKey` | Unique row ID inside the partition, for example `cat_a` or a feeding event ID. |
| `dataType` | Type of returned data. |
| `date` | Local date for date-based data. Empty for current status and latest alerts. |
| `catId` | Stable cat ID, for example `cat_a` or `cat_b`. |
| `catName` | Display name, for example `CatA` or `CatB`. |
| `currentCatUID` | Current RFID UID. |
| `lastFeedingCompletedTimeUtc` | Last completed feeding time in UTC. |
| `lastIntakeGrams` | Intake grams from the latest completed feeding. |
| `todayIntakeGrams` | Total intake grams for the current local date. |
| `targetDailyGrams` | Daily target grams. |
| `todayStatus` | One of `not_eaten`, `very_low_intake`, `under_target`, `normal`, `over_target`. |
| `feedingStartTimeUtc` | Feeding start time in UTC. Returned for feeding event rows. |
| `feedingEndTimeUtc` | Feeding end time in UTC. Returned for feeding event rows. |
| `durationSec` | Feeding duration in seconds. Returned for feeding event rows. |
| `intakeGrams` | Intake grams for a feeding event. |
| `alertId` | Alert ID. Returned for alert rows. |
| `alertType` | Alert type, for example `very_low_intake`, `over_target`, `unknown_rfid`, `invalid_payload`. |
| `severity` | Alert severity. |
| `message` | Alert message. |
| `status` | Alert status, usually `open`. |
| `payloadJson` | Full backend JSON as a string. Frontend can use `JSON.parse(row.payloadJson)` if it wants the compact original payload. |
| `operationId` | RFID rebind operation ID returned by `rebind-scan`; ESP32 must echo it in `tag_scanned`. |
| `trayIndex` | Feeder tray index for the selected cat: `0` for `cat_a`, `1` for `cat_b`. |
| `timeoutSec` | RFID scan timeout in seconds. Default frontend value is `120`. |
| `c2dStatus` | Whether the backend sent the C2D command to ESP32. Expected value is `sent`. |
| `command` | C2D command payload sent to ESP32. |
| `online` | Feeder online flag from IoT Hub. `true` when IoT Hub reports `connectionState` as `Connected`. |
| `connectionState` | Raw IoT Hub connection state, for example `Connected` or `Disconnected`. |
| `lastActivityTimeUtc` | Last IoT Hub activity time for the device. Use this as the visible "Last activity" time. |
| `deviceStatus` | IoT Hub device identity status, usually `enabled`. |
| `onlineCheckedAtUtc` | Backend time when the online status was checked. |

## Notes For Frontend

- This backend does not expose `isEating`.
- The visible status field should be `lastFeedingCompletedTimeUtc`.
- All timestamps returned by the backend are UTC.
- Date partitions use local feeder date with timezone `Australia/Perth`.
- For frontend testing, reading `current-status` is the best first integration check.
- For online/offline UI, use `GET /api/device-config-status` and its `online` field. Do not judge device online status only from `current-status.updatedAtUtc`, because cat status can be stale while the ESP32 is still connected.
- For RFID rebind, frontend must pass backend cat IDs: `cat_a` or `cat_b`.
- RFID rebind is asynchronous. Do not update the visible RFID UID immediately after `rebind-scan`; reload `current-status` after the device scan finishes.
- The old direct endpoint `POST /api/cats/{catId}/rfid` still exists for admin/debug updates, but frontend should use `POST /api/cats/{catId}/rfid/rebind-scan`.
- The function key is acceptable for simple testing, but should not be treated as a strong secret once placed in browser code.
