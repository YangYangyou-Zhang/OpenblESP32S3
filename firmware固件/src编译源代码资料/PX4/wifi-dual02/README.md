# dual02 effective source and build configuration

[简体中文](README_zh.md) · [Matching firmware and hardware results](../../../built已编译固件/PX4/OpenblESP32S3-wifi-dual02/README.md)

This snapshot contains the **56 final files identified by the build lock**, two generated configuration files and the original lock. The application SHA-256 is `7fb2305e4aa080a3fee6ab9d4453f95a4f152d4083c590df53825a1fff9c68d6`.

| File | Purpose |
|---|---|
| [overlay](overlay/) | Paths are relative to the PX4 source root. The snapshot includes board initialization, ROMFS startup, WiFi and battery modules, the USB driver, and the relevant NuttX and MAVLink Console code. |
| [standalone.lock.json](standalone.lock.json) | Upstream revisions, components and file digests. Merge the 10 `source_sha256` entries with the 51 `standalone_sha256` entries. The latter supplies the final digest for the five paths present in both, giving 56 entries. |
| [config/boardconfig](config/boardconfig) · [config/nuttx.config](config/nuttx.config) | Generated PX4 and NuttX configurations from the build. The latter was `out/NuttX/nuttx/.config` in the build tree. |
| [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS) | Run `sha256sum -c SOURCE-SHA256SUMS` from this directory to verify all 59 files above. |

## Changes relevant to operation

- **Startup and Console.** `openbl_boot_main` initializes NSH and returns. The startup script establishes USB MAVLink before starting WiFi and sensors. The application uses `SYSLOG_NONE` and null standard streams. MAVLink opens a pipe-backed shell on request. [Board entry](overlay/boards/openbl/esp32s3/src/init.c) · [rcS](overlay/ROMFS/openbl_esp32s3_wifi/init.d/rcS) · [On-demand shell](overlay/src/modules/mavlink/mavlink_shell.cpp)
- **USB correction.** The USB Serial/JTAG driver retains debug05's dual-core synchronization for its transmit, receive and interrupt paths. The driver uses the same critical section to protect shared buffer operations. [Driver source](overlay/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/esp32s3/esp32s3_usbserial.c)
- **WiFi settings.** Seven numeric parameters select the mode, ports and peer address. A separate interactive command edits the STA or AP credentials. The bench had `WIFI_MODE=1` and `IMU_INTEG_RATE=125` saved. The respective compiled defaults are `0` and `200`. [Parameter definitions](overlay/boards/openbl/esp32s3/src/openbl_wifi_params.c) · [Credential editor](overlay/boards/openbl/esp32s3/src/openbl_wifi.cpp)

## Build scope

The build used PX4 `090e22da`, NuttX `75819a38`, apps `8ff533be`, HAL `65d20bfe`, Xtensa GCC 13.2.0 and esptool 4.12.0. It selected `OPENBL_USB_ROLE=mavlink-noconsole` and `OPENBL_WIFI_PROVISIONING=1`. CMake used the `openbl_esp32s3_wifi` board configuration and `MinSizeRel`. Ninja built `openbl_wifi_bin` with one job.

A clean rebuild also requires the complete pinned PX4 and nested source trees, the NuttX tree index, HAL sources and component object repositories, 13 ESP32-S3 static libraries, six mbedTLS patches and LittleFS v2.5.1. The LittleFS source archive has SHA-256 `77acdd699fbc8c62efe1467a90de4bde133517fb370b10a538e25d341a11b4e1`. The archived files, generated configurations and previously built image were verified for this delivery. A clean build requires provisioning those dependencies separately.
