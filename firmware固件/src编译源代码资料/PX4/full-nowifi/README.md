# OpenblESP32S3 full no-WiFi — effective sources and build configuration

[中文说明](README_zh.md) · [Firmware, full-flash kit and verification](../../../built已编译固件/PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README.md)

This archive records the **114 overlay files** present in the build tree, the three generated configuration files and the build lock for the application with SHA-256 `7d631c5169cf0223802e4d6f20c519b1855bce85596dabb97ac716a9ab4e6f7d` (1,347,936 bytes, build time `Dec  2 2026 11:40:22`, parameter table 1,411 used / 1,432 metadata). The same overlay also contains the other variant's target definitions; files not used by this target are present in the tree but are not compiled into this image.

| File | Purpose |
|---|---|
| [overlay](overlay/) | Files kept at their relative paths under the PX4 root: board initialisation, ROMFS boot scripts, battery and WiFi modules, the MPU-60X0 driver, NuttX heap and USB serial adaptation, and build-logic allowlists. |
| [config/](config/) | The generated `boardconfig`, `nuttx.config` and `build_git_version.h` used by this build. |
| [build.lock.json](build.lock.json) | Upstream PX4/NuttX/apps/HAL commits, toolchain, the 13 ESP32-S3 static-library hashes, submodule pins, build identity and concurrency. |
| [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS) | Run `sha256sum -c SOURCE-SHA256SUMS` in this directory to verify every file. |

## Main changes in this build

- **BAT1 only**　`src/lib/battery/module.yaml` and its `CMakeLists.txt` generate a single battery instance for `openbl_esp32s3_full` / `openbl_esp32s3_nowifi`, removing the 12 `BAT2_*` and `BAT3_*` parameters. `openbl_battery_flight.cpp` reads `BAT1_V_DIV` (default 11.0, 1–30) and `BAT1_V_OFFSET` (default 0, −5–5 V) once per second before publishing `battery_status`.
- **Lower IMU rates**　The metadata minimum for `IMU_GYRO_RATEMAX` and `IMU_INTEG_RATE` is 50 Hz, and rcS now defaults both to 50; the EKF2 prediction interval defaults to 20 ms.
- **No-WiFi target**　Adds `openbl_esp32s3_nowifi`, `nuttx-config/nowifi` and `ROMFS/openbl_esp32s3_nowifi`, with target recognition in the root `CMakeLists.txt`, `cmake/px4_git.cmake`, `platforms/nuttx/cmake/init.cmake` and `src/lib/version/CMakeLists.txt`. The variant extends NuttX, ROMFS and board source selection. `src/modules/ekf2/EKF/CMakeLists.txt` applies the full build's EKF optimization to both variants.
- **Configuration label**　PX4 resolves configuration files with an unanchored regular expression, so the no-WiFi label is `nowifi`, not `full_nowifi`, which would select `full.px4board`. The constraint is recorded in `nowifi.px4board`.
- **Full-flash layout**　A 16 MB full-chip erase must be followed by the bootloader, partition table, application and an empty LittleFS parameter volume; the current firmware never auto-formats the parameter partition. The complete images and addresses are in the firmware package.

## Build scope and dependencies

Apply `overlay/` at the root of the pinned community PX4 tree. Select `openbl_esp32s3_nowifi` and build `openbl_nowifi_bin`. The build used PX4 `090e22da`, NuttX `75819a38`, apps `8ff533be`, HAL `65d20bfe`, Xtensa GCC 13.2.0, esptool 4.12.0 and 50 parallel jobs. The complete build also needs the pinned submodules and patched LittleFS v2.5.1. For a source tree exported without Git metadata, also copy `build-support/Tools/` to the PX4 root and provide the revision files checked by the version generator. Use the build time and application SHA-256 above to identify this image. Upstream licences apply to their respective files. [Community PX4 base](https://github.com/w2016561536/PX4-Autopilot/tree/090e22da07d36507529ec359ac8e8249f49ecf3e) · [Version generator](../build-support/Tools/openbl_diag1/version_header.py) · [Build lock](build.lock.json)
