# OpenblESP32S3 — ESP32-S3 brushed flight controller

[中文说明](README_zh.md)

OpenblESP32S3 supports ArduPilot (APM) and PX4 on the same board. Use each firmware family's own bootloader, partition layout and parameters.

## Firmware downloads

Compiled firmware is distributed through Releases. The repository holds the board sources, build configuration, flash guides and verification records. [Download index](firmware固件/built已编译固件/README.md) · [GitHub Releases](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases) · [Gitee Releases](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases)

### PX4 for N16R8

| Build | Connection | Verification | Flash guide |
|---|---|---|---|
| full WiFi | USB, TEL1/TEL2 and WiFi AP/STA MAVLink | USB and WiFi AP bench checks passed, including desktop QGC and manual checks on multiple devices | [WiFi](firmware固件/built已编译固件/PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/README.md) |
| full no-WiFi | USB and TEL1/TEL2 MAVLink | Build and static checks passed. Hardware testing pending | [No WiFi](firmware固件/built已编译固件/PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README.md) |

Both builds use the community PX4 v1.16.0-rc1 base and target ESP32-S3 N16R8 (16 MiB flash, 8 MiB PSRAM). They include the flight control stack, PWM, sensors/EKF2, magnetometer probing on both I²C buses, BAT1 voltage calibration on GPIO2 and LittleFS parameter storage. The table has 1,411 parameters. The IMU integration target and gyro publication limit default to 50 Hz. TEL1 uses TX GPIO21 and RX GPIO12.

Each PX4 kit uses a full-chip erase and writes a matched bootloader, partition table, application and blank LittleFS parameter volume. The WiFi build delivered all 1,411 parameters and telemetry over both USB and WiFi AP during the same disarmed bench run. Flight and actuator tests remain pending for both builds. [Effective sources and build locks](firmware固件/src编译源代码资料/PX4/README.md) · [Bench tools](tools/README.md)

### ArduPilot

- **ArduCopter 4.7.3 USB I²C r2 preview** adds SPL06 and BMP280 probing on both I²C buses, 15 I²C compass backends and 5 optical flow backends. Cross-build, static checks and host regressions passed. Hardware testing of r2 remains pending. [Downloads and flash guide](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-usb-i2c-r2/README.md) · [USB, WiFi, UART and sensor configuration](firmware固件/src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)
- **ArduCopter 4.7.3 spoolfix1** fixes the ground-idle release when ESC telemetry is unavailable. All 43 host checks passed. Hardware flashing and flight validation remain pending. The app starts at `0x20000`. [Firmware and flash guide](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md) · [Patch and regression results](firmware固件/src编译源代码资料/APM/spoolfix1.md)
- **ArduCopter 4.7.0-beta7 spoolfix1** is the retained patched beta version. [Firmware and flash guide](firmware固件/built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md)

## Board materials

- APM board definition and brushed-output defaults. [APM board sources](firmware固件/src编译源代码资料/APM/README.md) · [Default parameters](firmware固件/src编译源代码资料/APM/esp32s3Openbl/defaults.parm)
- PX4 pin, partition and IMU bring-up records. [Port assessment](firmware固件/src编译源代码资料/PX4/s3-bringup.md) · [Read-only IMU probe for APM](firmware固件/src编译源代码资料/PX4/read_imu_id.py)
- `Circuit_diagram电路图/`, `STL图纸/` and `PPT/` are reserved for schematics and PCB, mechanical drawings and interface diagrams. `param参数/` is reserved for hardware-tested parameter sets.
