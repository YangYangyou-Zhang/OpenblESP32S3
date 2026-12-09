# 已编译固件 / Compiled firmware

所有已编译固件（PX4 / ArduPilot）通过 GitHub 与 Gitee 的 Release 发布，本目录保存各版本发布包的说明（描述、烧录方法、注意事项）。固件文件本身不存放在仓库。
All compiled firmware (PX4 / ArduPilot) is published via GitHub and Gitee Releases; this directory keeps the per-version release descriptions (flash methods, notes). Firmware files are not stored in the repository.

## 版本说明 / Version notes

| 版本 / Version | 说明 / Description | Release |
|---|---|---|
| PX4 full WiFi v1.16.0-rc1 | [px4-full-wifi-v1.16.0-rc1.md](px4-full-wifi-v1.16.0-rc1.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-full-wifi-v1.16.0-rc1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/px4-full-wifi-v1.16.0-rc1) |
| PX4 full no-WiFi v1.16.0-rc1 | [px4-full-nowifi-v1.16.0-rc1.md](px4-full-nowifi-v1.16.0-rc1.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-full-nowifi-v1.16.0-rc1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/px4-full-nowifi-v1.16.0-rc1) |
| ArduCopter 4.7.3 USB I²C r3 | [apm-4.7.3-usb-i2c-r3.md](apm-4.7.3-usb-i2c-r3.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r3) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r3) |
| ArduCopter 4.7.3 spoolfix1 | [apm-4.7.3-spoolfix1.md](apm-4.7.3-spoolfix1.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-spoolfix1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-spoolfix1) |
| ArduCopter 4.7.0-beta7 spoolfix1 | [apm-4.7.0-beta7-spoolfix1.md](apm-4.7.0-beta7-spoolfix1.md) | [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.0-beta7-spoolfix1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.0-beta7-spoolfix1) |

## 烧录方式 / Flashing method

- **PX4 full**：解压 ZIP，用 esptool 整片擦除，按包内 README 的地址表写入 4 个镜像（bootloader `0x0`、分区表 `0x8000`、应用 `0x10000`、LittleFS `0x410000`），烧录后断电重启并连接 QGC。
- **APM**：按包内 README 的布局用同一套镜像烧录（bootloader `0x0`、分区表 `0x10000`、应用 `0x20000`）；整片擦除会清空参数和校准，烧录后断电重启。
- 不要混用不同版本的 bootloader / 分区表 / 应用；具体命令、串口映射与验证记录见各版本 md。
- **PX4 full**: extract the ZIP, use esptool to erase the whole chip, then write the four images per the package README (bootloader `0x0`, partition table `0x8000`, application `0x10000`, LittleFS `0x410000`); power-cycle and connect QGC.
- **APM**: flash the matching images with the layout in the package README (bootloader `0x0`, partition table `0x10000`, application `0x20000`); a full erase clears parameters/calibration — power-cycle after flashing.
- Do not mix bootloaders/partition tables/applications from different versions; see each version's md for commands, serial mapping and verification records.

每个 Release 包含 ZIP 和 SHA-256 清单；解压后可用 `sha256sum -c SHA256SUMS` 校验。
Each release contains a ZIP and SHA-256 lists; verify with `sha256sum -c SHA256SUMS` after extraction.

源码、构建配置与验证记录仍在 [`../src编译源代码资料/`](../src编译源代码资料/)。
Sources, build configuration and verification records remain in [`../src编译源代码资料/`](../src编译源代码资料/).
