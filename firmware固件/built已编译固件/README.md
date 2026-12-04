# 固件下载 / Firmware downloads

编译镜像随 Release 分发。各版本目录提供烧录说明、校验清单和验证记录。下载 ZIP 后解压，在解压目录执行 `sha256sum -c SHA256SUMS`。[GitHub Releases](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases) · [Gitee 发行版](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases)

Compiled images are distributed through Releases. Each version directory provides flash instructions, checksums and verification records. Extract the downloaded ZIP and run `sha256sum -c SHA256SUMS` in the extracted directory. [GitHub Releases](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases) · [Gitee Releases](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases)

## PX4（N16R8）

| 当前版本 / Current build | 验证 / Verification | 烧录说明 / Flash guide | 下载 / Download |
|---|---|---|---|
| full 带 WiFi / full WiFi | USB、WiFi AP、桌面 QGC 和多设备手测通过<br>USB, WiFi AP, desktop QGC and manual checks on multiple devices passed | [中文](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/README_zh.md) · [English](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/README.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-full-wifi-v1.16.0-rc1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases#release-px4-full-wifi-v1.16.0-rc1) |
| full 无 WiFi / full no-WiFi | 编译与静态校验通过，实板待测<br>Build and static checks passed, with hardware testing pending | [中文](PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README_zh.md) · [English](PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-full-nowifi-v1.16.0-rc1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases#release-px4-full-nowifi-v1.16.0-rc1) |

每个包包含引导（`0x0`）、分区表（`0x8000`）、应用（`0x10000`）和空白 LittleFS 参数卷（`0x410000`）。按一套包的说明整片擦除并烧录。[PX4 源码与构建配置](../src编译源代码资料/PX4/README.md)

Each kit contains the bootloader (`0x0`), partition table (`0x8000`), application (`0x10000`) and blank LittleFS parameter volume (`0x410000`). Use one kit's instructions to erase and flash the entire chip. [PX4 sources and build configuration](../src编译源代码资料/PX4/README.md)

## ArduPilot (APM)

| Release 标签<br>Tag | 烧录说明<br>Flash guide | 下载<br>Download |
|---|---|---|
| `apm-4.7.3-usb-i2c-r2` | [ArduCopter 4.7.3 USB I²C r2 预览版<br>ArduCopter 4.7.3 USB I²C r2 preview](APM/ArduCopter-4.7.3-usb-i2c-r2/README.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r2) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r2) |
| `apm-4.7.3-spoolfix1` | [ArduCopter 4.7.3](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-spoolfix1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-spoolfix1) |
| `apm-4.7.0-beta7-spoolfix1` | [ArduCopter 4.7.0-beta7](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.0-beta7-spoolfix1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.0-beta7-spoolfix1) |

APM 应用位于 `0x20000`，请使用 APM 烧录说明中的配套布局。

The APM application starts at `0x20000`. Use the matching layout in the APM flash guide.
