# OpenblESP32S3 full · USB and WiFi MAVLink full-function bench firmware

[中文说明](README_zh.md)

ESP32-S3-WROOM-1 N16R8 bench build that merges the sensors and dual02 lines into one application: sensors/EKF2, mixing and the control chain, eight brushed PWM outputs, GPIO2 battery voltage, probes on both I2C buses (including magnetometers), WiFi AP/STA with the manual credential editor, USB and WiFi MAVLink, LittleFS parameter persistence, and the complete table of 1,420 used parameters. USB carries MAVLink only; there is no permanent boot-log console, and the QGC MAVLink Console opens it on demand. **This is bench-test firmware: not flown, not armed, no actuator outputs driven.**

## Connecting QGroundControl

1. **USB**　Add a **Serial** link in **Comm Links** and select the board's port (COM68 on the bench). USB carries MAVLink directly; there is no boot-log stream.
2. **WiFi AP**　Join the wireless network `openblesp32s3` with password `12345678` (compiled defaults; `WIFI_AP_AUTO=1` starts the AP at boot). The AP is `172.29.247.1/24`; the first client receives `172.29.247.2`. The board listens on UDP `14556` and QGC listens on UDP `14550`. AP mode uses the fixed peer `172.29.247.2`. USB and WiFi can be connected at the same time.
3. **Console**　Open **Analyze Tools → MAVLink Console** on demand; both links support it. Closing the session releases it, and normal application operation has no raw console attached.

## Parameters and credentials

The full table has 1,420 used parameters (1,441 metadata entries). USB and WiFi each read it completely and both matched names to indexes.

| Parameter | Meaning | Compiled / bench value |
|---|---|---|
| `WIFI_MODE` | `0` off, `1` STA, `2` AP; compiled default `0`; boot sets `2` when `WIFI_AP_AUTO=1` | bench read-back `2` |
| `WIFI_AP_AUTO` | `1` starts the AP at boot; compiled default `1` | `1` |
| `WIFI_LPORT` | board local UDP port | `14556` |
| `WIFI_RPORT` | ground-station listening UDP port | `14550` |
| `WIFI_IP0`…`WIFI_IP3` | peer IPv4 octets; all zero means broadcast discovery in STA; AP uses its first DHCP lease | `0.0.0.0` |

Manual editor: run `openbl_wifi config` in the Console, choose `AP` or `STA`, enter the SSID and password at the prompts (empty keeps the current value, a non-empty entry replaces only that item), and confirm with `SAVE`. The change applies after about one second. Credentials are stored in plaintext in on-board flash and are not echoed in logs. Use a trusted link and do not commit real STA credentials or screenshots containing them. The factory AP SSID and password are public bench defaults and can be overwritten.

## Image and flashing

Update only an N16R8 board whose existing 16 MB bootloader and partition table match. The application starts at `0x10000` and is 1,827,216 bytes long (ends at `0x1ce190`, exclusive). The partition table starts at `0x8000`; the SHA-256 of its first 3,072 bytes is `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691`. After this write the full read-back matched, and the digests of the boot/NVS/PHY area, the parameter volume and the WiFi credential slots were unchanged. [Flash record](evidence/FLASH-APP.json)

Application SHA-256: `492f3faf71e5f60e2d85cd8b3b7f12f96971b278ad4ac84670ab1ab26d414d47`. After flashing over USB-JTAG, remove and re-apply power once; otherwise the application does not start (measured repeatedly).

[Application image](openbl_esp32s3_full.bin) · [Checksum manifest](SHA256SUMS) · [Effective sources, final configuration and build dependencies](../../../src编译源代码资料/PX4/full/README.md)

## Bench results, 2026-12-01

A 12-second receive window; the full tables were read one link at a time while telemetry arrived on both. The voltage is a bench-supply reading and is not calibrated.

| Link | Full parameters | Heartbeat | Attitude | Battery status | Last voltage | Disarmed | Attitude finite |
|---|---:|---:|---:|---:|---:|---|---|
| USB | 1420 | 19 | 238 | 10 | 22.286 V | yes | yes |
| WiFi AP | 1420 | 10 | 132 | 6 | 22.286 V | yes | yes |

- The USB Console reopened twice in 6.58 seconds each time, and the board kept one `mavlink_shell`; 60 individual parameter reads were answered 60/60. The IMU reported `FIFO overflow: 0 events`, `commander status` was Disarmed, and `ekf2 status` reported `attitude: 1`. [USB record](evidence/USB-CONSOLE-SESSIONS.json) · [Parameter-read record](evidence/USB-PARAM-READS.json)
- Saving manual AP credentials (the public factory values) brought the AP back, and `WIFI_AP_AUTO` was writable in both directions. Both links passed the private-credential-input probe. [Dual-link record](evidence/DUAL-LINK-01.json)
- Three software resets: the AP returned automatically; after reset WiFi read all 1,420 parameters and received attitude and battery telemetry; `WIFI_AP_AUTO=0` survived the reset and setting it back to `1` restored the AP with the STA credential record intact. [Reset record](evidence/REBOOT-PERSISTENCE.json)
- During the capture, `top` showed about 94.6% of time in tasks and 3.85% idle, with 32.8 KiB of internal heap free. This full-stack bench build makes no promised CPU headroom for flight.

## Limits and untested items

- Not flown, not armed and no actuator outputs driven; mixing, controllers and PWM were verified only for initialisation and the disarmed state.
- Battery voltage comes from the GPIO2 ADC and is not calibrated; current and remaining capacity are not provided.
- This board's bench has only the on-board IMU; the barometer and magnetometer drivers for both I2C buses are compiled in and probed, but no matching hardware was present to confirm detection.
- STA mode and the manual editor are included and the save path was verified; this acceptance used AP, and the stored STA network is unreachable from this bench.
- The desktop QGroundControl GUI was not exercised item by item (automated clients verified the protocols QGC uses); a physical power-cycle cold boot, long-run soak and simultaneous full-speed downloads on both links were not tested.
- AP mode is designed for one client, with the fixed peer set to the first DHCP lease `172.29.247.2`.
- In an extreme case, if the host stops reading the WiFi UDP socket for more than ten seconds in the middle of a full parameter transfer and then resumes, the board's WiFi UDP instance can keep reporting send errors; switching `WIFI_MODE` to `0` and back to `2` (or rebooting) recovers it. It did not reproduce with a continuously reading QGC-style client.
