# OpenblESP32S3 — ESP32-S3 brushed flight controller

[中文说明](README_zh.md)

OpenblESP32S3 supports ArduPilot (APM) and PX4 on the same board. Use each firmware family's own bootloader, partition layout and parameters.

## Wiring and pinout

These tables apply to ArduCopter 4.7.3 USB I²C r3 and the PX4 v1.16.0-rc1 full WiFi and full no-WiFi builds. The active interfaces use the same GPIO wiring across both firmware families. Check the header order and GPIO21 breakout for your board revision.

### Telemetry and GPS UARTs

| Interface | Flight controller TX | Flight controller RX | APM | PX4 |
|---|---|---|---|---|
| UART2 | `GPIO21` | `GPIO12` | `SERIAL2`, MAVLink 2 at 57600 baud by default | TEL1 (TELEM1), `MAV_x_CONFIG=101` |
| UART0 | `GPIO43` | `GPIO44` | `SERIAL0`, MAVLink 2 at 115200 baud by default | TEL2 (TELEM2), `MAV_x_CONFIG=102` |
| UART1 (GPS) | `GPIO17` | `GPIO18` | `SERIAL3`, GPS at 230400 baud by default | GPS1, `GPS_1_CONFIG=201` |

Use 3.3 V TTL signaling. Connect the controller’s TX to the module’s RX, connect the controller’s RX to the module’s TX, and share ground. APM leaves `SERIAL4`, `SERIAL6` and `SERIAL7` empty. Earlier APM r1 and r2 builds used TX `GPIO18` and RX `GPIO17` for UART1. Check GPS wiring against the table when upgrading to r3. [APM serial ports and protocols](firmware固件/src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)

### USB and WiFi

| Interface | Signals and GPIOs | APM | PX4 |
|---|---|---|---|
| Native USB | D− `GPIO19`, D+ `GPIO20` | `SERIAL5`, MAVLink 2 | USB MAVLink |
| WiFi | Onboard radio | `SERIAL1`, UDP `14550` | AP/STA MAVLink on full WiFi |

### I²C sensor ports

| SDA | SCL | APM bus | PX4 bus | Sensors |
|---|---|---|---|---|
| `GPIO11` | `GPIO10` | I2C0, internal software I²C at 400 kHz | Bus 1 (`-b 1`), internal hardware I2C0 | Onboard MPU-60X0-class IMU at `0x68`. The bus also probes barometers and compasses according to the firmware settings. |
| `GPIO40` | `GPIO41` | I2C1, external hardware I²C at 100 kHz | Bus 2 (`-b 2`), external hardware I2C1 | External barometers and compasses. APM r2/r3 also supports PX4Flow at `0x42` by default. |

The onboard IMU was confirmed on the bench. For external modules, wire SDA to SDA and SCL to SCL, and share ground. [Onboard IMU test record](firmware固件/src编译源代码资料/PX4/s3-bringup.md#L12)

- **APM r2/r3** probes BMP280 and SPL06 at `0x76` and `0x77` on both buses and probes I²C compasses including QMC5883L/P and HMC5883L. Connect PX4Flow to external I2C1, set `FLOW_TYPE=1` and reboot. **APM r1** probes for the BMP280 at `0x76` and `0x77` on I2C0. [APM sensor list and optical flow configuration](firmware固件/src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)
- **Both PX4 full builds** probe BMP280, SPL06, MS5611 and BMP388 at `0x76` and `0x77` on Bus 1 and Bus 2. Both buses also probe for QMC5883L, HMC5883, IST8310, LIS3MDL, RM3100 and AK8963 compasses. [PX4 startup probes](firmware固件/src编译源代码资料/PX4/full-wifi/overlay/ROMFS/openbl_esp32s3_full/init.d/rcS#L48) · [PX4 bus definitions](firmware固件/src编译源代码资料/PX4/full-wifi/overlay/boards/openbl/esp32s3/src/board_config.h#L56)

### Battery voltage ADC

| Signal | GPIO | ADC channel | APM | PX4 |
|---|---|---|---|---|
| Scaled battery voltage from the divider | `GPIO2` | `ADC1_CH1` | `BATT_VOLT_PIN=2`, calibrate with `BATT_VOLT_MULT` and `BATT_VLT_OFFSET` | BAT1, calibrate with `BAT1_V_DIV` and `BAT1_V_OFFSET` |

### PWM outputs

| Output channel | GPIO | APM function parameter | PX4 output and function parameter |
|---|---|---|---|
| 1 | `GPIO1` | `SERVO1_FUNCTION` | MAIN1 · `PWM_MAIN_FUNC1` |
| 2 | `GPIO3` | `SERVO2_FUNCTION` | MAIN2 · `PWM_MAIN_FUNC2` |
| 3 | `GPIO4` | `SERVO3_FUNCTION` | MAIN3 · `PWM_MAIN_FUNC3` |
| 4 | `GPIO5` | `SERVO4_FUNCTION` | MAIN4 · `PWM_MAIN_FUNC4` |
| 5 | `GPIO6` | `SERVO5_FUNCTION` | MAIN5 · `PWM_MAIN_FUNC5` |
| 6 | `GPIO7` | `SERVO6_FUNCTION` | MAIN6 · `PWM_MAIN_FUNC6` |
| 7 | `GPIO8` | `SERVO7_FUNCTION` | MAIN7 · `PWM_MAIN_FUNC7` |
| 8 | `GPIO9` | `SERVO8_FUNCTION` | MAIN8 · `PWM_MAIN_FUNC8` |

Motor assignments follow each output channel’s function parameter. [APM output definitions](firmware固件/src编译源代码资料/APM/esp32s3Openbl/hwdef.dat#L34) · [PX4 output definitions](firmware固件/src编译源代码资料/PX4/full-wifi/overlay/boards/openbl/esp32s3/src/timer_config.cpp#L34)

### Other interfaces

| Interface | APM | PX4 |
|---|---|---|
| RC receiver input | `GPIO14` reserved for RMT RX, with RC decoding disabled | Unassigned |
| Board status LED | Unassigned | Unassigned |
| Peripheral SPI and SD card | Unassigned | Unassigned |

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

- **ArduCopter 4.7.3 USB I²C r3 preview** matches PX4 GPIO wiring, with GPS TX on `GPIO17` and RX on `GPIO18`. Both I²C buses probe SPL06 and BMP280, and the build includes 15 I²C compass backends and 5 optical flow backends. Cross-compilation, static checks and host regressions passed. Hardware testing of r3 remains pending. [Downloads and flash guide](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-usb-i2c-r3/README.md) · [USB, WiFi, UART and sensor configuration](firmware固件/src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)
- **ArduCopter 4.7.3 spoolfix1** fixes the ground-idle release when ESC telemetry is unavailable. All 43 host checks passed. Hardware flashing and flight validation remain pending. The app starts at `0x20000`. [Firmware and flash guide](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md) · [Patch and regression results](firmware固件/src编译源代码资料/APM/spoolfix1.md)
- **ArduCopter 4.7.0-beta7 spoolfix1** is the retained patched beta version. [Firmware and flash guide](firmware固件/built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md)

## Board materials

- APM board definition and brushed-output defaults. [APM board sources](firmware固件/src编译源代码资料/APM/README.md) · [Default parameters](firmware固件/src编译源代码资料/APM/esp32s3Openbl/defaults.parm)
- PX4 pin, partition and IMU bring-up records. [Port assessment](firmware固件/src编译源代码资料/PX4/s3-bringup.md) · [Read-only IMU probe for APM](firmware固件/src编译源代码资料/PX4/read_imu_id.py)
- `Circuit_diagram电路图/`, `STL图纸/` and `PPT/` are reserved for schematics and PCB, mechanical drawings and interface diagrams. `param参数/` is reserved for hardware-tested parameter sets.
