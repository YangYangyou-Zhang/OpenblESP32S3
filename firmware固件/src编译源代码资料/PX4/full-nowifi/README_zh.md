# OpenblESP32S3 full 无 WiFi 有效源码与构建配置

[English](README.md) · [对应固件、整片烧录包与验证记录](../../../built已编译固件/PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README_zh.md)

本目录保存本次构建树中的 **114 份叠加文件**、3 份生成配置和构建锁，对应应用 SHA-256 `7d631c5169cf0223802e4d6f20c519b1855bce85596dabb97ac716a9ab4e6f7d`，大小 1,347,936 字节，构建时间 `Dec  2 2026 11:40:22`，参数表 1,411 项已使用 / 1,432 项元数据。同一叠加层也包含另一变体的目标定义；未参与本目标的文件只是保留在树中，不会编入本镜像。

| 文件 | 用途 |
|---|---|
| [overlay](overlay/) | 按 PX4 根目录相对路径保存的板级初始化、ROMFS 启动脚本、电池与 WiFi 模块、MPU-60X0 驱动、NuttX 堆与 USB 串口适配、构建逻辑允许列表等。 |
| [config/](config/) | 本次构建实际生成的 `boardconfig`、`nuttx.config` 和 `build_git_version.h`。 |
| [build.lock.json](build.lock.json) | 上游 PX4/NuttX/apps/HAL 提交、工具链、13 个 ESP32-S3 静态库哈希、子模块指针、本次构建身份与并行度。 |
| [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS) | 在本目录执行 `sha256sum -c SOURCE-SHA256SUMS` 核验全部文件。 |

## 本版主要改动

- **仅保留 BAT1**　`src/lib/battery/module.yaml` 与同目录 `CMakeLists.txt` 对 `openbl_esp32s3_full` / `openbl_esp32s3_nowifi` 生成单实例电池参数，删除 `BAT2_*`、`BAT3_*` 共 12 项。`openbl_battery_flight.cpp` 每秒读取 `BAT1_V_DIV`（默认 11.0，1–30）和 `BAT1_V_OFFSET`（默认 0，−5–5 V）后发布 `battery_status`。
- **IMU 降速**　`IMU_GYRO_RATEMAX` 与 `IMU_INTEG_RATE` 的元数据最小值改为 50 Hz，rcS 默认值改为 50；EKF2 预测间隔默认 20 ms。
- **无 WiFi 目标**　新增 `openbl_esp32s3_nowifi`、`nuttx-config/nowifi`、`ROMFS/openbl_esp32s3_nowifi`，并在根 `CMakeLists.txt`、`cmake/px4_git.cmake`、`platforms/nuttx/cmake/init.cmake` 和 `src/lib/version/CMakeLists.txt` 中登记该目标。NuttX、ROMFS 和板级源码选择也纳入该变体。`src/modules/ekf2/EKF/CMakeLists.txt` 对两版使用同一 EKF 优化设置。
- **配置标签**　PX4 的配置解析使用非锚定正则，因此无 WiFi 标签取 `nowifi` 而不是 `full_nowifi`，避免被解析成 `full.px4board`。该限制已写在 `nowifi.px4board` 注释中。
- **完整刷写**　16 MB 整片擦除后需同时写引导、分区表、应用和空白 LittleFS 参数卷；当前固件不会自动格式化参数分区。完整镜像和地址见固件包。

## 构建范围与依赖

将 `overlay/` 应用到固定版本的社区 PX4 源码根目录，选择 `openbl_esp32s3_nowifi` 并编译 `openbl_nowifi_bin`。本次使用 PX4 `090e22da`、NuttX `75819a38`、apps `8ff533be`、HAL `65d20bfe`、Xtensa GCC 13.2.0、esptool 4.12.0 和 50 个并行任务。完整构建还需固定的子模块及打补丁后的 LittleFS v2.5.1。使用无 Git 元数据的源码导出时，还需将 `build-support/Tools/` 复制到 PX4 根目录下，并按版本生成器的检查提供版本文件。请以上方的构建时间和应用 SHA-256 确认镜像身份。各文件沿用各自的上游许可证。[社区 PX4 基础源码](https://github.com/w2016561536/PX4-Autopilot/tree/090e22da07d36507529ec359ac8e8249f49ecf3e) · [版本生成器](../build-support/Tools/openbl_diag1/version_header.py) · [构建锁](build.lock.json)
