# Firmware downloads / 固件下载

Compiled images for the OpenblESP32S3 (N16R8, 16 MB) board are **not stored in this git repository**.
Every build is published as a release asset, so a clone of this repository contains sources and documentation only.
The per-version folders in this directory keep the flash instructions, verification records and `SHA256SUMS`; the binaries they reference are release assets.

本仓库不存放编译好的固件二进制，克隆本仓库只包含源码与文档。本目录下各版本子目录保留烧录说明、验证记录和 `SHA256SUMS`，其中列出的二进制作为 Release 附件发布。

| Platform | Releases (GitHub) | Mirror (Gitee) |
|---|---|---|
| All releases | <https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases> | <https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases> |

## Available releases

| Tag | Package folder | What to flash |
|---|---|---|
| [`apm-4.7.3-spoolfix1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-spoolfix1) | `APM/ArduCopter-4.7.3-d9c5097c-spoolfix1` | `ardupilot.bin` at `0x20000`; bootloader and partition table only on a blank module |
| [`apm-4.7.0-beta7-spoolfix1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.0-beta7-spoolfix1) | `APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1` | Same layout as 4.7.3 |
| [`px4-diag1-v1.16.0-rc1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-diag1-v1.16.0-rc1) | `PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da` | 4 MB layout: bootloader + partition table + `openbl_esp32s3_diag.bin` |
| [`px4-sensors-v1.16.0-rc1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-sensors-v1.16.0-rc1) | `PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da` | 16 MB layout: bootloader + partition table + `openbl_esp32s3_sensors.bin`; power-cycle after USB-JTAG flashing |
| [`px4-wifi-dual02`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-wifi-dual02) | `PX4/OpenblESP32S3-wifi-dual02` | 16 MB layout application; dual-link (USB + WiFi) bench build |
| [`px4-full-v1.16.0-rc1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-full-v1.16.0-rc1) | `PX4/OpenblESP32S3-full-v1.16.0-rc1-090e22da` | 16 MB layout application `openbl_esp32s3_full.bin` at `0x10000`; power-cycle after USB-JTAG flashing |

## 可用版本

| 标签 | 包目录 | 烧录方式 |
|---|---|---|
| [`apm-4.7.3-spoolfix1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-spoolfix1) | `APM/ArduCopter-4.7.3-d9c5097c-spoolfix1` | `ardupilot.bin` 写到 `0x20000`；只有空片才需要引导和分区表 |
| [`apm-4.7.0-beta7-spoolfix1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.0-beta7-spoolfix1) | `APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1` | 地址布局同 4.7.3 |
| [`px4-diag1-v1.16.0-rc1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-diag1-v1.16.0-rc1) | `PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da` | 4 MB 布局：引导 + 分区表 + `openbl_esp32s3_diag.bin` |
| [`px4-sensors-v1.16.0-rc1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-sensors-v1.16.0-rc1) | `PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da` | 16 MB 布局：引导 + 分区表 + `openbl_esp32s3_sensors.bin`；USB-JTAG 刷完必须断电重启 |
| [`px4-wifi-dual02`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-wifi-dual02) | `PX4/OpenblESP32S3-wifi-dual02` | 16 MB 布局应用；USB + WiFi 双链路台架版 |
| [`px4-full-v1.16.0-rc1`](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-full-v1.16.0-rc1) | `PX4/OpenblESP32S3-full-v1.16.0-rc1-090e22da` | 16 MB 布局应用 `openbl_esp32s3_full.bin` 写到 `0x10000`；USB-JTAG 刷完必须断电重启 |

Each release also carries a `SHA256SUMS` asset; verify a download with `sha256sum -c SHA256SUMS`.
每个 Release 另附 `SHA256SUMS`，可用 `sha256sum -c SHA256SUMS` 校验。

Sources, board definitions and build configuration remain in [`../src编译源代码资料/`](../src编译源代码资料/).
源码、板级定义与构建配置仍在 [`../src编译源代码资料/`](../src编译源代码资料/)。
