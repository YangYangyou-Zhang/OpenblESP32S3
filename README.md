# OpenblESP32S3 — ESP32-S3 brushed flight controller

[中文说明](README_zh.md)

This project follows the OpenblH743 directory layout and keeps two firmware families: **ArduPilot (APM)** and **PX4**. They target the same ESP32-S3 board, but their firmware, parameters and flash layouts are not interchangeable.

## Firmware status

- **ArduPilot:** Use the [ArduCopter 4.7.3 spoolfix1 firmware and flash instructions](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md) for new bench tests. This Openbl build is based on the [official 4.7.3 tag](firmware固件/src编译源代码资料/APM/releases/4.7.3/README.md). **The fix releases ground idle; it does not change attitude estimation or motor mixing.** Without ESC telemetry the old code never ran the takeoff check, so all motors kept receiving the same idle command. See the [root cause, patch locations and verification](firmware固件/src编译源代码资料/APM/spoolfix1.md). All 43 host checks passed; **it has not been flashed or flown**. The app starts at `0x20000`, not `0x0`.
- **Older firmware:** Only the [patched 4.7.0-beta7](firmware固件/built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md) is retained. Unpatched images are not distributed; the before-fix regression evidence remains available.
- **PX4:** Official v1.18.0 has no S3 target for this board; the community S3 pinout, flash layout and default airframe do not match. See the [port assessment](firmware固件/src编译源代码资料/PX4/s3-bringup.md) and [read-only IMU probe](firmware固件/src编译源代码资料/PX4/read_imu_id.py) for use with APM. The current bench image is the [Openbl PX4 sensors firmware](firmware固件/built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md) for the N16R8 module (16 MB flash): a 16 MB partition layout with a runtime-QIO bootloader; at boot it starts MAVLink, sensors, commander and the MPU-60X0-class IMU (500 Hz ODR / 250 Hz reads, zero FIFO overflows), and EKF2 outputs attitude at 2670.82 µs average. The BMP280/SPL06 barometer drivers are compiled in, with no barometer fitted on this unit; the 8 MB PSRAM works but stays disabled (using it as the system heap halves EKF speed). **No motor output or flight capability; not flown.** Flash bootloader, partition table and application together; the earlier [diag1 firmware](firmware固件/built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md) stays archived in its 4 MB layout. A power cycle is required after flashing over USB-JTAG.

## Where to find things

- [Board sources](firmware固件/src编译源代码资料/): APM board files and a [note on the brushed output default](firmware固件/src编译源代码资料/APM/README.md); PX4 references and initial bench-test goals.
- [Firmware builds](firmware固件/built已编译固件/): APM keeps the fixed 4.7.3 and 4.7.0-beta7 builds. PX4 separately archives the Openbl `sensors` and `diag1` segmented images, ELF, flash manifest and verification record. The `sensors` and `gcs` target sources, the 16 MB bootloader project, build patches and checksum manifest are under [PX4/sensors](firmware固件/src编译源代码资料/PX4/sensors/README.md).
- [Schematics and PCB](Circuit_diagram电路图/), [mechanical drawings](STL图纸/) and [interface diagrams and images](PPT/): reserved for this board's own materials. No H743 hardware files were copied.
- [Parameter sets](param参数/): reserved for future hardware-tested settings. The current APM build defaults are archived as [defaults.parm](firmware固件/src编译源代码资料/APM/esp32s3Openbl/defaults.parm) beside the board definition.

## Current bench state (2026-11-29, not yet packaged into the firmware builds folder)

Bench build on top of `PX4/sensors` (N16R8, 16 MB); sources live on the build server and artifacts in the bench workspace. It has not replaced the delivered image in [Firmware builds](firmware固件/built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md) yet.

- **Parameter persistence (verified on hardware):** LittleFS is mounted on the `params` partition (`0x410000`, 256 KB) of the 16 MB table, and PX4 stores the whole parameter set as one file (`params.txt`) through `param_set_default_file` / `param_load_default` (loaded at boot, saved on change). Measured: `param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → reset → reads back `2.7500`. `SYS_AUTOSTART`, sensor calibration and similar values now survive a reboot.
- **Dual PWM mode:** `PWM_MAIN_TIM0/TIM1` selects the output mode — 50/100/200/400 Hz produce 1–2 ms ESC pulses (brushless), anything above 400 Hz (default 16000) produces a 0–100 % duty cycle (brushed direct drive); the same mapping covers GPIO1/3/4/5/6/7/8/9. Changing the rate at runtime needs a cold boot.
- **Airframes and custom mixing:** an `airframes/4099_custom` template and rcS branch; `SYS_AUTOSTART` and the other selection parameters can now be persisted.
- **WiFi (work in progress, paused):** the NuttX 12.10 ESP32-S3 WiFi port builds and links against the HAL vendor libraries, and `wlan0` registers, takes a static IP and answers `wapi show`; however, starting the station association or the SoftAP makes the vendor library spin at 100 % CPU and never return. PHY enable (fine after skipping PLL tracking), netdev registration, the WAPI tool and IP configuration were ruled out; this is taken as an incompatibility between this NuttX port and the HAL 5.1.c vendor libraries. Next step is aligning the HAL version or using an external WiFi module. The SoftAP problem is the same one.
- **Wired ground-station forwarding:** the bench tool `mavlink_udp_bridge.py` forwards MAVLink from the USB CDC to local UDP 14550 so QGC can connect over a UDP link for manual testing.
