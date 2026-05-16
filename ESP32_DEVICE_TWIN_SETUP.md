# ESP32 Azure IoT Hub Device Twin Setup

This document is for the ESP32 firmware developer. It explains how the ESP32 should connect to Azure IoT Hub, read Device Twin configuration, apply RFID changes, and report configuration sync status.

## Device Connection

IoT Hub host:

```text
multicatfeeder.azure-devices.net
```

IoT Hub name:

```text
multicatfeeder
```

Device ID:

```text
feeder-esp32-01
```

Device connection string:

```text
HostName=multicatfeeder.azure-devices.net;DeviceId=feeder-esp32-01;SharedAccessKey=CxX1INt69XaLI1jM8P8z3aGaJkHxX7KemKY1bh2gAlk=
```

Current device identity status:

```text
status: enabled
auth type: sas
connection state at last check: Disconnected
last activity time: 2026-05-14T13:08:32.8317266Z
```

Use the device connection string only on the ESP32/device side. Do not use backend service connection strings, Azure Storage connection strings, Function App keys, or Azure CLI user credentials in firmware.

## Required Device Twin Behavior

The ESP32 must not hard-code cat RFID UIDs in firmware.

On startup, the ESP32 should:

1. Connect to Azure IoT Hub using the device connection string.
2. Read Device Twin `properties.desired`.
3. Build a local RFID mapping from `cats`.
4. Store the applied `configVersion`.
5. Report the applied configuration through Device Twin `properties.reported`.

While running, the ESP32 should:

1. Listen for desired property patch updates.
2. Check whether the received `configVersion` is newer than the currently applied version.
3. If newer, refresh the local RFID mapping.
4. Report the new applied version after the update succeeds.

## Current Desired Twin Configuration

The ESP32 should read this structure from Device Twin `properties.desired`:

```json
{
  "configVersion": 1,
  "cats": {
    "cat_a": {
      "catName": "CatA",
      "catUID": "B9BD18C9",
      "minimumMeaningfulIntakeGrams": 2.0,
      "targetDailyGrams": 60.0
    },
    "cat_b": {
      "catName": "CatB",
      "catUID": "0420D6BAFD1691",
      "minimumMeaningfulIntakeGrams": 2.0,
      "targetDailyGrams": 60.0
    }
  },
  "feedingRules": {
    "allowUnknownRfid": false,
    "minFeedingIntervalHours": 8
  }
}
```

Fields the ESP32 must support:

```text
configVersion
cats.<catId>.catName
cats.<catId>.catUID
cats.<catId>.targetDailyGrams
cats.<catId>.minimumMeaningfulIntakeGrams
feedingRules.allowUnknownRfid
feedingRules.minFeedingIntervalHours
```

The current cat IDs are:

```text
cat_a
cat_b
```

RFID UID values should be treated as exact string IDs. Recommended firmware handling:

```text
uppercase
no spaces
no separators unless the RFID reader library requires them internally
```

## Reported Twin Properties

After applying desired configuration, the ESP32 should update Device Twin `properties.reported`.

Use this format:

```json
{
  "configVersionApplied": 1,
  "knownCats": {
    "cat_a": "B9BD18C9",
    "cat_b": "0420D6BAFD1691"
  },
  "lastSyncTime": "2026-05-16T08:00:00Z"
}
```

Required reported fields:

```text
configVersionApplied
knownCats
lastSyncTime
```

`lastSyncTime` should be UTC ISO 8601 time.

The backend uses `configVersionApplied` to check whether the ESP32 has applied the latest RFID configuration. If this field is missing or old, the backend may report the device config as out of sync.

## RFID Change Flow

RFID changes are made from the backend/admin side, not by changing ESP32 firmware.

When a cat RFID changes, the backend will:

1. Update the cat profile.
2. Preserve old RFID history.
3. Increment `configVersion`.
4. Push new Device Twin desired properties.

The ESP32 should then receive the desired property update, apply the new `catUID`, and report the new `configVersionApplied`.

Example desired twin after changing `cat_a` RFID:

```json
{
  "configVersion": 2,
  "cats": {
    "cat_a": {
      "catName": "CatA",
      "catUID": "NEW_UID_HERE",
      "minimumMeaningfulIntakeGrams": 2.0,
      "targetDailyGrams": 60.0
    },
    "cat_b": {
      "catName": "CatB",
      "catUID": "0420D6BAFD1691",
      "minimumMeaningfulIntakeGrams": 2.0,
      "targetDailyGrams": 60.0
    }
  },
  "feedingRules": {
    "allowUnknownRfid": false,
    "minFeedingIntervalHours": 8
  }
}
```

Expected reported twin after applying it:

```json
{
  "configVersionApplied": 2,
  "knownCats": {
    "cat_a": "NEW_UID_HERE",
    "cat_b": "0420D6BAFD1691"
  },
  "lastSyncTime": "2026-05-16T08:05:00Z"
}
```

## Feeding Complete Telemetry

After recognizing a cat and completing a feeding measurement, the ESP32 should send telemetry to IoT Hub using this JSON format:

```json
{
  "deviceId": "feeder-esp32-01",
  "catName": "CatA",
  "catUID": "B9BD18C9",
  "event": "feeding_complete",
  "feedingStartTime": 1778918400,
  "feedingEndTime": 1778918700,
  "durationSec": 300,
  "intakeGrams": 12.5
}
```

Telemetry requirements:

```text
event must be feeding_complete
feedingStartTime is a Unix timestamp in seconds
feedingEndTime is a Unix timestamp in seconds
durationSec should equal feedingEndTime - feedingStartTime
intakeGrams must be numeric and must not be negative
catUID must match one of the Device Twin desired catUID values
deviceId should be feeder-esp32-01
```

## Handling Unknown RFID

Current cloud setting:

```text
feedingRules.allowUnknownRfid = false
```

Recommended ESP32 behavior:

1. If scanned RFID matches a configured `catUID`, proceed with normal feeding logic.
2. If scanned RFID is unknown and `allowUnknownRfid` is `false`, do not treat it as a known cat.
3. Optionally send diagnostic telemetry/logging for unknown RFID, but do not send a normal `feeding_complete` event as if it belonged to CatA or CatB.

## Acceptance Checklist

The integration is working when:

```text
ESP32 connects to IoT Hub as feeder-esp32-01
ESP32 reads Device Twin desired properties
ESP32 applies cat_a and cat_b RFID UIDs from desired twin
ESP32 reports configVersionApplied
ESP32 reports knownCats
ESP32 updates reported properties again after desired configVersion changes
ESP32 sends feeding_complete telemetry with the configured catUID
```

## Security Notes

The device connection string in this document contains the ESP32 device key.

Do not share it publicly.
Do not commit it to a public repository.
Do not put backend/admin connection strings into ESP32 firmware.
If the key is leaked, regenerate the device key in Azure IoT Hub and update the ESP32 firmware/config.
