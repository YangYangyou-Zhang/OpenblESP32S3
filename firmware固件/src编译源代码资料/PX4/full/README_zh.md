# OpenblESP32S3 full 有效源码与构建配置

[English](README.md) · [对应固件与实板记录](../../../built已编译固件/PX4/OpenblESP32S3-full-v1.16.0-rc1-090e22da/README_zh.md)

该归档保存 **96 份最终叠加文件**、3 份生成配置、构建锁与被取代文件记录。对应应用 SHA-256 为 `492f3faf71e5f60e2d85cd8b3b7f12f96971b278ad4ac84670ab1ab26d414d47`。

| 文件 | 用途 |
|---|---|
| [overlay](overlay/) | 保留 PX4 根目录下的相对路径。包含板级初始化与配置、ROMFS 启动脚本、WiFi 与电池模块、MAVLink 节流钩子、MPU-60X0 驱动、NuttX 堆与 PSRAM 栈适配、USB Serial/JTAG 驱动和网络栈文件。 |
| [config/](config/) | 本次构建实际生成的 `boardconfig`、`nuttx.config`（原构建树中的 `out/NuttX/nuttx/.config`）和 `build_git_version.h`。 |
| [build.lock.json](build.lock.json) | 上游 PX4/NuttX/apps/HAL 提交、Xtensa GCC 13.2.0、esptool 4.12.0、6 个 mbedTLS 补丁名、13 个 ESP32-S3 静态库哈希和子模块指针。 |
| [superseded-inherited.txt](superseded-inherited.txt) | 两个与旧叠加层同名的文件（`board.h`、`mavlink_main.cpp`）：保留最终构建版本，并列记录两版 SHA-256。 |
| [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS) | 在本目录执行 `sha256sum -c SOURCE-SHA256SUMS` 可核验全部文件。 |

## 主要改动区域

- **启动与角色**　`openbl_esp32s3_full` 目标在开机时先启动 USB MAVLink，再启动 WiFi AP、传感器、估计与控制链；不保留常驻原始控制台，MAVLink Console 按需创建。[rcS](overlay/ROMFS/openbl_esp32s3_full/init.d/rcS) · [板级入口](overlay/boards/openbl/esp32s3/src/init.c) · [board.h](overlay/boards/openbl/esp32s3/nuttx-config/include/board.h)
- **MAVLink 节流**　板级宏 `BOARD_MAVLINK_MIN_INTERVAL_US` 把网络实例的主循环下限设为 60 ms，并通过 `mavlink_main.cpp` 的钩子生效。[mavlink_main.cpp](overlay/src/modules/mavlink/mavlink_main.cpp) · [board_config.h](overlay/boards/openbl/esp32s3/src/board_config.h)
- **WiFi**　七个数字参数控制模式、端口和对端地址；AP 模式使用固定对端与单客户端 DHCP 租约，出厂 AP 凭据公开；交互流程单独处理 STA/AP 的 SSID 与口令。[参数](overlay/boards/openbl/esp32s3/src/openbl_wifi_params.c) · [控制](overlay/boards/openbl/esp32s3/src/openbl_wifi_control.cpp) · [网络](overlay/boards/openbl/esp32s3/src/openbl_wifi_net.cpp)
- **传感器与估计**　MPU-60X0 以 500 Hz ODR 运行、每 4 ms 读 FIFO，并校验 `SMPLRT_DIV` 回读；本目标对 `ecl_EKF` 与 `output_predictor` 使用 `-O2`；`LoadMon` 适配双核空闲统计。[MPU9250_I2C.cpp](overlay/src/drivers/imu/invensense/mpu9250/MPU9250_I2C.cpp) · [EKF CMake](overlay/src/modules/ekf2/EKF/CMakeLists.txt) · [LoadMon.cpp](overlay/src/modules/load_mon/LoadMon.cpp)
- **内存与 SMP**　Xtensa 内核/用户任务按类型分配堆，用户任务栈进 PSRAM；8 MB PSRAM 并入公共堆，USB 与 WiFi 驱动保留内部堆。[xtensa_mm.h](overlay/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/common/xtensa_mm.h) · [xtensa_createstack.c](overlay/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/common/xtensa_createstack.c) · [esp32s3_usbserial.c](overlay/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/esp32s3/esp32s3_usbserial.c)
- **电池与诊断**　GPIO2 ADC 电池电压、板级 heap/CPU 诊断与参数全量标记。[openbl_battery_flight.cpp](overlay/boards/openbl/esp32s3/src/openbl_battery_flight.cpp) · [openbl_diag.c](overlay/boards/openbl/esp32s3/src/openbl_diag.c)

## 构建范围与依赖

实际构建使用 PX4 `090e22da`、NuttX `75819a38`、apps `8ff533be`、HAL `65d20bfe`、Xtensa GCC 13.2.0 和 esptool 4.12.0，目标为 `openbl_esp32s3_full`，USB 角色为 MAVLink。

从零重建还需完整的固定版 PX4 及嵌套源树、NuttX 树索引、HAL 源码、13 个 ESP32-S3 静态库、6 个 mbedTLS 补丁以及 LittleFS v2.5.1（源压缩包 SHA-256 `77acdd699fbc8c62efe1467a90de4bde133517fb370b10a538e25d341a11b4e1`，见 dual02 源码归档）。这些依赖和构建编排脚本不在本目录中。本目录覆盖最终镜像实际使用的源码叠加层、生成配置与版本锁；上游许可证保持不变。
