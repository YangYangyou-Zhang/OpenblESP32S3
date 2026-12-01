# OpenblESP32S3 full effective sources and build configuration

[中文说明](README_zh.md) · [Firmware and bench records](../../../built已编译固件/PX4/OpenblESP32S3-full-v1.16.0-rc1-090e22da/README.md)

This archive holds **96 final overlay files**, three generated configuration files, the build lock and a record of superseded files. The corresponding application SHA-256 is `492f3faf71e5f60e2d85cd8b3b7f12f96971b278ad4ac84670ab1ab26d414d47`.

| File | Purpose |
|---|---|
| [overlay](overlay/) | Files kept at their relative paths under the PX4 root: board initialisation and configuration, ROMFS boot scripts, WiFi and battery modules, the MAVLink throttle hook, the MPU-60X0 driver, NuttX heap and PSRAM-stack adaptation, the USB Serial/JTAG driver and network-stack files. |
| [config/](config/) | The generated `boardconfig`, `nuttx.config` (the build tree's `out/NuttX/nuttx/.config`) and `build_git_version.h`. |
| [build.lock.json](build.lock.json) | Upstream PX4/NuttX/apps/HAL commits, Xtensa GCC 13.2.0, esptool 4.12.0, the six mbedTLS patch names, 13 ESP32-S3 static-library hashes and submodule pins. |
| [superseded-inherited.txt](superseded-inherited.txt) | Two files also present in an older overlay (`board.h`, `mavlink_main.cpp`): the final build version is kept and both SHA-256 values are recorded. |
| [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS) | Run `sha256sum -c SOURCE-SHA256SUMS` in this directory to verify every file. |

## Main areas of change

- **Boot and USB role**　The `openbl_esp32s3_full` target starts USB MAVLink first, then the WiFi AP, sensors and the estimation/control chain. There is no permanent raw console; the MAVLink Console is created on demand. [rcS](overlay/ROMFS/openbl_esp32s3_full/init.d/rcS) · [board entry](overlay/boards/openbl/esp32s3/src/init.c) · [board.h](overlay/boards/openbl/esp32s3/nuttx-config/include/board.h)
- **MAVLink throttle**　The board macro `BOARD_MAVLINK_MIN_INTERVAL_US` lowers the network instance's main-loop floor to 60 ms and is applied through the hook in `mavlink_main.cpp`. [mavlink_main.cpp](overlay/src/modules/mavlink/mavlink_main.cpp) · [board_config.h](overlay/boards/openbl/esp32s3/src/board_config.h)
- **WiFi**　Seven numeric parameters select the mode, ports and peer address. AP mode uses a fixed peer and a single-client DHCP lease; the factory AP credentials are public. The interactive flow handles STA/AP SSIDs and passwords separately. [parameters](overlay/boards/openbl/esp32s3/src/openbl_wifi_params.c) · [control](overlay/boards/openbl/esp32s3/src/openbl_wifi_control.cpp) · [network](overlay/boards/openbl/esp32s3/src/openbl_wifi_net.cpp)
- **Sensors and estimation**　The MPU-60X0 runs at a 500 Hz ODR, reads its FIFO every 4 ms and checks `SMPLRT_DIV` read-back. This target builds `ecl_EKF` and `output_predictor` with `-O2`; `LoadMon` is adapted to dual-core idle accounting. [MPU9250_I2C.cpp](overlay/src/drivers/imu/invensense/mpu9250/MPU9250_I2C.cpp) · [EKF CMake](overlay/src/modules/ekf2/EKF/CMakeLists.txt) · [LoadMon.cpp](overlay/src/modules/load_mon/LoadMon.cpp)
- **Memory and SMP**　Xtensa allocates kernel and user task stacks from different heaps, and user stacks live in PSRAM; the 8 MB PSRAM joins the common heap while the USB and WiFi drivers keep internal RAM. [xtensa_mm.h](overlay/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/common/xtensa_mm.h) · [xtensa_createstack.c](overlay/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/common/xtensa_createstack.c) · [esp32s3_usbserial.c](overlay/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/esp32s3/esp32s3_usbserial.c)
- **Battery and diagnostics**　GPIO2 ADC battery voltage, board-level heap/CPU diagnostics and full parameter-usage marking. [openbl_battery_flight.cpp](overlay/boards/openbl/esp32s3/src/openbl_battery_flight.cpp) · [openbl_diag.c](overlay/boards/openbl/esp32s3/src/openbl_diag.c)

## Build scope and dependencies

The actual build used PX4 `090e22da`, NuttX `75819a38`, apps `8ff533be`, HAL `65d20bfe`, Xtensa GCC 13.2.0 and esptool 4.12.0, with target `openbl_esp32s3_full` and the MAVLink USB role.

Rebuilding from scratch also needs the complete pinned PX4 tree and its nested sources, the NuttX tree index, HAL sources, the 13 ESP32-S3 static libraries, the six mbedTLS patches and LittleFS v2.5.1 (source archive SHA-256 `77acdd699fbc8c62efe1467a90de4bde133517fb370b10a538e25d341a11b4e1`, as recorded in the dual02 source archive). Those dependencies and the build orchestration scripts are not part of this directory. This directory covers the source overlay actually used by the final image, the generated configuration and the version lock; upstream licences are unchanged.
