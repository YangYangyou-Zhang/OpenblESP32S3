# PX4 源码与构建配置 / PX4 sources and build configuration

两版面向 ESP32-S3 N16R8（16 MiB Flash、8 MiB PSRAM），基于社区 PX4 `v1.16.0-rc1` 的 `090e22da` 提交。每个目录保存对应镜像构建时的叠加源码、生成配置、依赖锁与源码校验清单。

Both variants target ESP32-S3 N16R8 (16 MiB flash, 8 MiB PSRAM) and use commit `090e22da` from the community PX4 `v1.16.0-rc1`. Each directory contains the overlay sources, generated configuration, dependency lock and source checksums for its image.

| 目标 / Target | 源码 / Sources | 固件说明 / Firmware guide |
|---|---|---|
| `openbl_esp32s3_full` | [中文](full-wifi/README_zh.md) · [English](full-wifi/README.md) | [中文](../../built已编译固件/PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/README_zh.md) · [English](../../built已编译固件/PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/README.md) |
| `openbl_esp32s3_nowifi` | [中文](full-nowifi/README_zh.md) · [English](full-nowifi/README.md) | [中文](../../built已编译固件/PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README_zh.md) · [English](../../built已编译固件/PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README.md) |

## 共用资料 / Shared material

- 两套整片烧录包共用的引导与分区表工程。Bootloader and partition table project shared by both full-chip flash kits. [16 MiB QIO bootloader](bootloader-16mb/README.md)
- 引脚、分区和传感器的移植调查。Pin, partition and sensor bring-up investigation. [S3 bring-up assessment](s3-bringup.md)
- 在运行 APM 的板上只读查询 IMU 的 `WHO_AM_I`。Read the IMU `WHO_AM_I` while the board is running APM. [IMU probe](read_imu_id.py)

较早的诊断、传感器、双链路和 full 源码与实测记录可从 Git 历史查阅。

Git history retains the source and test records for earlier diagnostic, sensor, dual-link and full builds.
