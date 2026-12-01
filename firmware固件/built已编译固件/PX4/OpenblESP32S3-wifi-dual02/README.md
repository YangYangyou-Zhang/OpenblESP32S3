# OpenblESP32S3 dual02 · USB and WiFi MAVLink bench firmware

[简体中文](README_zh.md)

This ESP32-S3-WROOM-1 N16R8 bench application runs MAVLink over USB and onboard WiFi simultaneously. Both links provide parameters, attitude, battery voltage and an on-demand MAVLink Console. The bench configuration omits Commander, arming, controllers, PWM and actuator outputs.

## Connect with QGroundControl

1. **USB.** Under **Application Settings → Comm Links**, add a **Serial** link and select the board's port (`COM68` on the test machine). USB carries MAVLink directly. Close any running Python serial-to-UDP bridge to give QGC the port.
2. **WiFi STA.** Connect the ground station to the board's LAN and have QGC listen on UDP `14550`. The board listens on `14556`. The bench has `WIFI_MODE=1` saved and uses broadcast discovery with all four peer-address octets set to zero.
3. **On-demand Console.** Under **Analyze Tools → MAVLink Console**, run `ver all` to see the build time `Dec  1 2026 15:04:52`. The application runs without a permanent raw console on USB or UART0. In two software resets the first valid USB MAVLink frame arrived after about 5.3 seconds, following brief bootloader output. [Startup observation](evidence/USB-BOOT-SIGNATURES-09.json)

## Parameters and credentials

Search for `WIFI_` under **Parameters**. Both links can edit the numeric settings. About one second after the last change, the application reapplies the WiFi configuration. When changing ports over WiFi, reconnect on the new endpoint or continue over USB.

| Parameter | Meaning | Value read back on the dual02 bench |
|---|---|---|
| `WIFI_MODE` | `0` off, `1` STA, `2` AP. The compiled default is `0`. | `1` |
| `WIFI_LPORT` | Local UDP port on the board | `14556` |
| `WIFI_RPORT` | UDP listening port on the ground station | `14550` |
| `WIFI_IP0`, `WIFI_IP1`, `WIFI_IP2`, `WIFI_IP3` | Four ground station IPv4 octets. All zero enables broadcast discovery. | `0.0.0.0` |

For first-time STA setup, connect over USB. Run `openbl_wifi config` in the MAVLink Console, select `STA` or `AP`, enter the SSID and password at the prompts, and confirm with `SAVE`. Then select the mode under Parameters. With existing credentials, a blank entry keeps that field and a nonempty entry replaces it. Run the same command again for subsequent edits. Use a trusted link and disable client-side echo and logging. The values travel over MAVLink and the board stores credentials in plaintext flash. Desktop QGC input history has not been tested.

## Image and flash layout

This application-only update requires an N16R8 with the matching bootloader and 16 MB partition table already installed. A blank module needs separate provisioning. Write the 1,285,680-byte application at `0x10000`. The exclusive image end is `0x149e30`. The first 3,072 bytes of the tested partition table at `0x8000` have SHA-256 `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691`. Full application readback matched. The bench compared the boot and partition area, parameter volume and WiFi credential slots before and after the write. [Application](openbl_esp32s3_wifi.bin) · [Checksums](SHA256SUMS) · [Flash record](evidence/FLASH-APP-01.json)

Application SHA-256 is `7fb2305e4aa080a3fee6ab9d4453f95a4f152d4083c590df53825a1fff9c68d6`. [Effective source, final configuration and build dependencies](../../../src编译源代码资料/PX4/wifi-dual02/README.md)

## Hardware results on 2026-12-01

During the same **60.015-second** host receive window the board stayed disarmed in `STANDBY`, attitude values were finite, and current and remaining battery capacity were reported as unknown. Counts below are messages received at the host. Parameter operations ran sequentially on each link. [Dual-link run](evidence/DUAL-MAVLINK-10.json)

| Link | Heartbeats | Attitude | Battery status | Last voltage | Bad frames in the full run | Used parameters enumerated |
|---|---:|---:|---:|---:|---:|---:|
| USB | 60 | 901 | 30 | 21.637 V | 0 | 231 |
| WiFi STA | 69 | 1048 | 35 | 21.637 V | 0 | 231 |

- For `WIFI_LPORT`, the pre-write read, SET acknowledgement and independent readback each produced a distinct frame. Each link's ordinary parameter receive sequence was `239 → 240 → 241`. Both links released and reopened the Console. [Frame receipts](evidence/DUAL-MAVLINK-10-RECEIPTS.json)
- USB changed the board port from `14556` to `14557`. WiFi received telemetry at the new port and changed it back to `14556`. Trial 04 failed on a later USB parameter read timeout. Fresh sessions in trial 05 read all seven restored settings on both links. [Port changes 04](evidence/CROSS-LINK-PORT-04.json) · [Independent readback 05](evidence/CROSS-LINK-READBACK-05.json)
- Each Console saved once with both credential fields blank, and STA returned to ready both times. After a separate software reset, STA rejoined automatically and both links read all seven WiFi settings plus the bench's persisted `IMU_INTEG_RATE=125`. Both links had zero bad frames in the 30-second post-reset scoring window. USB recorded one before the window. [Repeated SAVE](evidence/CREDENTIAL-BLANK-SAVE-06.json) · [Software reset](evidence/WARM-PERSISTENCE-07.json)
- Early trial 01 saw a USB bad frame before parameter writes, 02 stopped during the WiFi same-value operation at an undetermined substep, and 03 passed its 30-second dual-link test. The final host tools passed 215 regression tests across nine suites. [01](evidence/DUAL-MAVLINK-01.json) · [02](evidence/DUAL-MAVLINK-02.json) · [03](evidence/DUAL-MAVLINK-03.json) · [Host regression](evidence/HOST-PARAM-RECEIPT-REGRESSION-03.log)

Automated clients exercised QGC's protocols on hardware. Desktop QGC operation, replacement with different nonempty credentials, dual02 AP mode and a nonzero peer IPv4 address, physical cold boot, motion response, voltage calibration and endurance remain untested.
