> 发布页 / Release: [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r3) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r3)
>
> 本文件描述该版本发布包的内容、烧录方法与注意事项；固件文件不存放在本仓库，请从 Release 下载。文中相对链接指向仓库内的详细说明/验证文件。
> This document describes the release package, its flashing method and notes. The firmware files are not stored in this repository — download them from the release. Relative links point to the detailed documentation/evidence in this repository.

---

# OpenblESP32S3 · ArduCopter 4.7.3 USB I²C r3

运行时版本为 `ArduCopter V4.7.3 OpenblS3-USB-I2C-r3 (d9c5097c)`。适用 OpenblESP32S3 N16R8。GPS（APM `SERIAL3`、UART1）用 TX `GPIO17`、RX `GPIO18`，与 PX4 full 接线一致。从 APM r1 或 r2 升级时请核对 GPS 模块的 TX/RX 接线。[首页引脚表](../../README_zh.md#接线与引脚)

The runtime version is `ArduCopter V4.7.3 OpenblS3-USB-I2C-r3 (d9c5097c)`, for OpenblESP32S3 N16R8. GPS (APM `SERIAL3`, UART1) uses TX `GPIO17` and RX `GPIO18`, matching PX4 full. Check the GPS module’s TX/RX wiring when upgrading from APM r1 or r2. [GPIO wiring](../../README.md#wiring-and-pinout)

## 下载与烧录 / Download and flash

下载 `OpenblESP32S3-ArduCopter-4.7.3-usb-i2c-r3.zip` 和外层 SHA-256 清单。解压后用 `sha256sum -c SHA256SUMS` 核对包内文件。[GitHub 预览版](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r3) · [Gitee 预览版](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r3) · [ZIP SHA-256](APM/ArduCopter-4.7.3-usb-i2c-r3/apm-4.7.3-usb-i2c-r3-SHA256SUMS.txt)

Download `OpenblESP32S3-ArduCopter-4.7.3-usb-i2c-r3.zip` and its SHA-256 file. After extraction, run `sha256sum -c SHA256SUMS` to verify the contents. [GitHub preview](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r3) · [Gitee preview](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r3) · [ZIP SHA-256](APM/ArduCopter-4.7.3-usb-i2c-r3/apm-4.7.3-usb-i2c-r3-SHA256SUMS.txt)

| 烧录地址<br>Flash offset | 文件<br>File | 大小<br>Size |
| --- | --- | ---: |
| `0x0` | `bootloader/bootloader.bin` | 19,520 B |
| `0x10000` | `partition_table/partition-table.bin` | 3,072 B |
| `0x20000` | `ardupilot.bin` | 1,720,400 B |

请使用同一个包里的三个镜像。整片擦除会清空板上参数和校准，切换前请导出所需数据。烧录后断电重启。[烧录命令、串口映射和传感器配置](../src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)

Use the three matching images from the same package. A full-chip erase clears the stored parameters and calibration. Export the settings you need, then power-cycle after flashing. [Flash command, port mapping and sensor setup](../src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)

## 传感器与验证 / Sensors and validation

- 板载 MPU-60X0 类 IMU 位于 I2C0 `0x68`。SPL06 和 BMP280 在 I2C0 和 I2C1 各探测 `0x76`、`0x77`。r3 链接 15 个 I²C 罗盘后端与 5 个光流后端。<br>The onboard MPU-60X0-class IMU is on I2C0 at `0x68`. Both I2C0 and I2C1 probe SPL06 and BMP280 at `0x76` and `0x77`. r3 links 15 I²C compass backends and 5 optical flow backends.
- r3 镜像的 UART、I²C、ADC 和 PWM GPIO 与两版 PX4 full 的配置一致。43 项 spoolfix1、19 项软件 I²C 主机回归及三段镜像校验通过。r3 实板启动、GPS 收发及传感器识别待测。<br>The r3 image’s UART, I²C, ADC and PWM GPIO assignments match both PX4 full builds. All 43 spoolfix1 and 19 software I²C host checks passed, along with validation of the three flash images. r3 hardware boot, GPS traffic and sensor detection await bench tests. [核验记录 / Build verification](APM/ArduCopter-4.7.3-usb-i2c-r3/build-verification.json)
- r1 台架通过 USB 与 WiFi 同时读全 884 项参数、分别重连和电压偏移掉电保存。<br>The r1 bench verified simultaneous downloads of all 884 parameters over USB and WiFi, independent reconnects and voltage offset persistence.
