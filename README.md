<div align="right">

**English** · [Bahasa Indonesia](README.id.md)

</div>

# Pintu Pintar: a smart door lock with layered authentication

[![ESP32](https://img.shields.io/badge/ESP32-E7352C?style=flat-square&logo=espressif&logoColor=white)](#tech-stack)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-F5822A?style=flat-square&logo=platformio&logoColor=white)](#tech-stack)
[![MQTT](https://img.shields.io/badge/MQTT-660066?style=flat-square&logo=mqtt&logoColor=white)](#tech-stack)
[![FastAPI](https://img.shields.io/badge/FastAPI-009688?style=flat-square&logo=fastapi&logoColor=white)](#tech-stack)
[![Python](https://img.shields.io/badge/Python-3776AB?style=flat-square&logo=python&logoColor=white)](#tech-stack)
[![SQLite](https://img.shields.io/badge/SQLite-003B57?style=flat-square&logo=sqlite&logoColor=white)](#tech-stack)
[![Flutter](https://img.shields.io/badge/Flutter-02569B?style=flat-square&logo=flutter&logoColor=white)](#tech-stack)

Pintu Pintar opens a door with an RFID card, a fingerprint or a phone app, with scheduled access rights and a record of every event. A door panel (an ESP32 with an RFID reader and a fingerprint sensor) checks credentials against an access list stored on the device, then drives a solenoid. The decision is made on the device, so the door works when the network or the internet is down. The device connects to a Raspberry Pi gateway over MQTT to sync the access list, send the log and receive open commands from a Flutter app. It is an IoT and security thesis project covering circuit, firmware, network and app.

**Product form:** an IoT device (door lock), a local gateway and a mobile app, with a full thesis documentation pack.

## Table of contents

- [Background](#background)
- [Roles and permissions](#roles-and-permissions)
- [Features](#features)
- [Benefits](#benefits)
- [Design reference](#design-reference)
- [Architecture](#architecture)
- [Tech stack](#tech-stack)
- [Data model](#data-model)
- [Key flows](#key-flows)
- [Security and reliability](#security-and-reliability)
- [Testing](#testing)
- [Development phases](#development-phases)
- [Customization](#customization)
- [Status](#status)
- [Getting started](#getting-started)
- [Author](#author)

## Background

An ordinary key leaves no trace of who entered and when, and a spare key is hard to revoke from someone no longer entitled. Boarding houses, small offices and labs need access only at certain hours, and a guest should not keep access after leaving. For students, an "open the door with RFID" project usually stops at one relay with no security discussion.

A smart lock combines electronics, embedded systems, networking, cryptography and an app, and has clear research questions: how reliable is it, how safe against replay and card cloning, and what happens when power or internet fails.

## Roles and permissions

One client per installation, not multi-tenant: one building, boarding house or office owns an installation (which may have several doors). Roles are access control inside that one client, enforced on the gateway and re-checked by the device. Hiding a button in the app is never the control.

| Role | Who | Can | Cannot |
| --- | --- | --- | --- |
| **Owner** | The owner of the building or lab | Everything: doors and zones, authentication level per zone, all users, schedules, credentials, keys and rotation, safe mode, remote-open policy, firmware updates, the full log, backups | Edit or delete an access event or the audit log; open a door that is disabled for remote opening |
| **Manager** | A trusted person who manages residents | Add and remove residents and guests, set their schedules within the owner's limits, register and revoke cards and fingerprints, see the log for their zones, disable a credential at once | Change keys, safe mode, firmware or zone policy, see zones they do not manage, delete log entries |
| **Resident** | A person with standing access | Open allowed doors by card, fingerprint or app, see their own log, report a lost card, invite a guest if the owner allows it | See other people's log, change their own schedule, register credentials for others |
| **Guest** | A visitor with time-limited access | Open the allowed door within the window the host set | See any log, invite others, keep access after the end time |

The device re-checks every credential against its own list, so a stolen app session cannot grant more than the role allows. Security-affecting actions (credential changes, key rotation, safe-mode changes, remote opens, factory reset) are written to the audit log with who, what and when.

## Features

**Layered authentication**
- Three levels: RFID card only (general zone), card plus fingerprint (sensitive zone), and the app with the phone's biometrics. The level is set per zone by the owner.
- A card is accepted only if its UID is registered, not revoked and within schedule. The UID alone is not a secret and can be cloned, so a challenge-response is used on cards that support it, and the log marks which cards are UID-only.
- A fingerprint is matched inside the sensor; the template never leaves it. A finger can be enrolled for several people but the match must return the enrolled slot, which is mapped to a user.
- Three failures in a row lock the reader for 60 seconds, send an alert and are logged; the lock time grows if failures continue. A valid credential does not bypass an active lockout.
- Feedback for the person at the door: an LED and a buzzer pattern per result (opened, denied, outside schedule, locked out, low battery), so nobody has to guess.

**Scheduled access rights**
- Rules per user: days of the week, start and end time, and validity dates; guest access expires automatically and cannot be extended by the guest.
- A rule may cross midnight (for example a night-shift window), and exclusion dates (holidays) can be added.
- The schedule is evaluated on the device using an RTC clock, so it still applies when the network is down. The clock is synced from the gateway whenever possible, and a clock that drifts beyond a limit raises an alert; if the RTC loses power, time-based rules fail closed (deny) while always-allowed rules still work.
- Revocation reaches the device within 5 seconds when online. Offline it applies at the next sync, and a limit on how long the list may be stale decides what the device does after that limit (keep working with a warning, or deny non-owner credentials) as the owner chose.

**Access log and monitoring**
- Every event (opened, denied, door open too long, door forced, tamper, power event, remote command) is logged with a timestamp, credential source and result.
- The log is kept on the device in a ring buffer and synced to the gateway with sequence numbers, so gaps are detected; it cannot be altered from the app. The gateway keeps it per door and offers filters by user, door and result and a CSV export.
- A magnetic sensor detects a door left open beyond the time limit and a door opened without a valid credential (forced); both raise an alert to the owner and manager.
- A residents' view shows only their own events; a "who is in" view is not provided, because presence tracking is not a goal of the product.

**Remote opening**
- An open command from the app requires phone biometric confirmation and is limited to 15 seconds; the device rejects an expired command.
- Every command carries a one-time sequence number and is signed, to prevent replay; the device remembers the last accepted number, and a number that goes backwards is rejected and logged.
- The owner can disable remote opening per door, and a door in a sensitive zone can require the second factor even for the app.
- A remote command is confirmed back to the app only after the device reports the solenoid actually acted, not when the message is sent.

**Failure safety**
- Power loss: a backup battery keeps the device and solenoid alive. At critical battery the door enters a defined safe mode, selectable per door: stay locked (with an emergency mechanical key), or unlock if it is an evacuation route. An evacuation route never depends on the network.
- Network loss: the device still verifies from the local list and keeps logging; the gateway shows the door as offline after missed heartbeats.
- A watchdog resets a hung device, and a reset in the middle of writing the access list leaves the previous valid list in place (the new list is written to a second slot and switched only after a checksum passes).
- Factory reset only through a physical button on the inside, with a hold time, and it is logged when the device next connects.
- The solenoid on-time is limited so it cannot burn, and the relay is driven low on boot before anything else.

**Key management**
- Scheduled and manual rotation of communication keys; the device receives the new key over an encrypted channel and confirms before the old one is revoked, so a failed rotation does not lock the device out.
- Each device has its own certificate; a lost or stolen device can have its certificate revoked at the gateway.
- A lost card is revoked once in the app, effective on all doors; revocation is also kept as a list on each device until the next sync confirms it.
- Firmware updates are signed; the device refuses an unsigned or older image, and keeps the previous image to roll back after a failed boot.

**Gateway and app**
- The gateway runs Mosquitto and a FastAPI service on a Raspberry Pi; it keeps the master access list, pushes changes to devices, collects logs and exposes the API for the app.
- The Flutter app lists doors with status (locked, open, offline, low battery), today's entries, alerts, a user and credential manager for managers, and a remote-open button with biometric confirmation.
- Push notifications (through an optional adapter) for a forced door, an open door, a low battery and a lockout; with the adapter off, alerts still appear in the app.

**Thesis documentation pack:** circuit schematic and parts list, threat model (replay, card cloning, physical forcing, power attack), open-latency and read-success tests, power-loss tests and test cases with results.

## Benefits

**For the student (thesis author):** a complete IoT project with real security discussion that can be demonstrated live at the defence.

**For end users:** access without a physical key, revocable instantly, with a clear entry trail, and a door that still behaves safely when power or internet fails.

## Design reference

Follows `../../refrensi-design/mobile/mobile-crypto-wallet-faceid-home.png`, chosen because its flow is about account security on a phone. What the image shows and what is borrowed: a monochrome white screen with black line illustrations; a "Choose a faster way to log in" screen with a large black pill button (Face ID) and a grey one below it (create a PIN) for the biometric activation flow; a Home screen with horizontal "Top movers" style cards holding mini charts and green and red badges (used here for door status and today's entries); rows with arrows for choosing a door; and a bell icon at the top right for alerts. Red is only for denials or a forced door.

## Architecture

```mermaid
flowchart LR
    A["Card / fingerprint"] --> B["ESP32<br/>access list + schedule + RTC"] --> C["Solenoid"]
    B -- "MQTT / TLS" --> D["Raspberry Pi gateway<br/>Mosquitto + FastAPI + SQLite"]
    D <--> E["Flutter app"]
    D -. "optional adapter" .-> F["Push (FCM)"] -.-> E
```

## Tech stack

The device sits at the door on house power with a backup battery, a local Wi-Fi that sometimes drops, and users opening the door with full hands, so latency must be low. The open decision is made on the device, not in the cloud.

| Layer | Technology | Why |
| --- | --- | --- |
| Device | ESP32 with an RC522 or PN532 RFID reader, an optical fingerprint sensor, a solenoid via relay/MOSFET, a magnetic sensor and an RTC module | Local verification without internet; built-in Wi-Fi for sync. |
| Firmware | C++ with PlatformIO (Arduino framework on ESP32) and FreeRTOS tasks | Separate read, network and actuator tasks, encrypted storage, and pure logic that can be unit-tested on a computer. |
| Gateway | Raspberry Pi with Mosquitto | A local mediator so the door stays in sync even when the internet is down. |
| Protocol | MQTT over TLS with a per-device certificate | Light, two-way and supports per-device credentials. |
| Service | Python (FastAPI) with SQLite, one database per client | Small load; one file is enough. Not multi-tenant. |
| Mobile app | Flutter with local biometrics | One codebase for Android and iOS; access to biometric sensors. |
| Notifications | FCM push through an adapter | Forced-door alerts; can be switched off by configuration. |
| Quality | Unity tests (PlatformIO), pytest, ruff, flutter analyze, flutter test | The access-rule logic is tested without hardware. |

## Data model

Door, Zone, Device, User, Credential (card, fingerprint, phone), AccessRule, Schedule, ExclusionDate, RemoteCommand, AccessEvent, Alert, CommunicationKey, DeviceCertificate, FirmwareVersion, SyncState, AuditLog.

## Key flows

- **Local open:** read the credential, check the local list, check revocation, check the schedule, (a second factor for a sensitive zone), drive the solenoid for the allowed time, log the event, sync.
- **Remote open:** `requested`, phone biometrics, a signed sequenced command, verified by the device (signature, expiry, sequence), `executed` or `rejected` (expired, repeated number), `confirmed` after the solenoid reports.
- **Credential:** `registered`, `active`, then `expired` or `revoked`; a revoked credential is pushed to every door and kept as a deny entry until confirmed.
- **List sync:** the gateway sends a versioned list, the device writes it to the spare slot, checks the checksum, switches slots and acknowledges; on failure the old list stays.
- **Lockout:** three failures, 60 seconds locked, alert sent, longer lock if it repeats.
- **Power:** mains, battery, critical battery, then the configured safe mode; the transitions are logged.
- **Key rotation:** the gateway sends the new key over the current channel, the device confirms, the old key is revoked, and a missing confirmation keeps the old key.

## Security and reliability

- Device safety: the solenoid's on-time is limited so it does not burn; safe mode at critical battery, and an evacuation route never depends on the network.
- Credential secrets are stored encrypted in device flash; the fingerprint never leaves the sensor.
- Commands are signed, sequenced and time-limited; per-device certificates can be revoked.
- The device re-checks everything locally; the gateway and the app can only add or remove entries from the list, never bypass it.
- The log cannot be altered from the app and is numbered so gaps show; daily backup of the gateway database.
- Firmware updates are signed, with rollback on a failed boot.
- Personal data is limited to what access needs (a name or alias and a credential id); no camera, location or presence tracking.

## Testing

- Device tests: latency from card to open door, read success over 100 attempts per credential type, behaviour when power drops and the battery runs out, when Wi-Fi drops, and on a sudden reset in the middle of writing the list.
- Security tests: replay of an open command, a command with a backwards sequence number, a registered card revoked then tried, a schedule outside hours, a cloned UID against a challenge-response card, and the reader locking after three failures.
- Logic tests that run on a computer without hardware (windows across midnight, exclusion dates, an RTC that lost power).
- Gateway tests: the sync protocol, a duplicate or out-of-order log batch, a missed heartbeat, and permissions per role.
- App tests: an expired command is rejected, the offline flow, and biometric failure.
- A restore test of the gateway database backup.

## Development phases

1. One RFID reader opens the solenoid with a local list.
2. Schedule, RTC, fingerprint and the access log.
3. MQTT gateway, the mobile app and remote opening with confirmation.
4. Power and network safety, key rotation and security testing.

## Customization

The number of doors and zones, access schedules, the authentication level per zone, open duration, safe mode on power loss, the allowed staleness of the offline list, remote-open policy and notification recipients, through configuration.

## Status

The project skeleton is installed: a PlatformIO firmware project (`firmware/`), a FastAPI gateway service (`gateway/`) and a Flutter app (`app/`). The gateway and the app have passing starter tests and CI, and the firmware has a small access-window function with unit tests that run on a computer. Features are not implemented yet.

Not verified: the ESP32 firmware has **not been compiled** (the ESP32 toolchain is not installed in the environment that prepared this skeleton), nothing has run on real hardware, Mosquitto is not wired in, and the Flutter app has not been built or run on a phone or emulator.

## Getting started

### Requirements

- Python 3.12+ and [uv](https://docs.astral.sh/uv/)
- Flutter 3.44+ (Dart 3.12+)
- [PlatformIO Core](https://platformio.org/install/cli) for the firmware
- An ESP32 board, a Raspberry Pi and Mosquitto are needed later, not for the skeleton

### 1. Gateway (API)

```bash
cd gateway
uv venv .venv
VIRTUAL_ENV=.venv uv sync --active
cp .env.example .env
.venv/bin/uvicorn pintu_gateway.main:app --reload     # http://127.0.0.1:8000  (health check: /health)
```

### 2. App

```bash
cd app
flutter pub get
flutter run                                            # needs an emulator or device
```

### 3. Firmware

```bash
cd firmware
pio test -e native          # logic tests on your computer, no hardware needed
pio run -e esp32dev         # compiles for ESP32 (downloads the toolchain; not run so far)
```

### Tests

```bash
cd gateway && .venv/bin/ruff check . && .venv/bin/pytest
cd app && flutter analyze && flutter test
cd firmware && pio test -e native
```

### Deployment

Run the gateway on the Raspberry Pi with Mosquitto and flash the firmware with PlatformIO. Containerisation, if wanted, is done by hand on the VPS and is not part of this repository.

## Author

**Rizky Eka Haryadi**  
[GitHub](https://github.com/Rizky28eka) · [LinkedIn](https://www.linkedin.com/in/rizky28eka/) · [Portfolio](https://heyeka.io)
