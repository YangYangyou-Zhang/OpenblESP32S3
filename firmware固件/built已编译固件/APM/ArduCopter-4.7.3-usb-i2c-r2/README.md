# OpenblESP32S3 · ArduCopter 4.7.3 USB I²C r2

运行时版本为 `ArduCopter V4.7.3 OpenblS3-USB-I2C-r2 (d9c5097c)`。适用 OpenblESP32S3 N16R8。USB 与 WiFi 支持 MAVLink 2，并保留三个硬件 UART 和 GPIO2 电池电压输入。

The runtime version is `ArduCopter V4.7.3 OpenblS3-USB-I2C-r2 (d9c5097c)`. It targets the OpenblESP32S3 N16R8 board. USB and WiFi support MAVLink 2, alongside three hardware UARTs and GPIO2 battery voltage input.

## 下载与烧录 / Download and flash

下载 `OpenblESP32S3-ArduCopter-4.7.3-usb-i2c-r2.zip` 和外层 SHA-256 清单。解压后用 `sha256sum -c SHA256SUMS` 核对包内文件。[GitHub 预览版](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r2) · [Gitee 预览版](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r2) · [ZIP SHA-256](apm-4.7.3-usb-i2c-r2-SHA256SUMS.txt)

Download `OpenblESP32S3-ArduCopter-4.7.3-usb-i2c-r2.zip` and its SHA-256 file. After extraction, run `sha256sum -c SHA256SUMS` to verify the contents. [GitHub preview](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r2) · [Gitee preview](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-usb-i2c-r2) · [ZIP SHA-256](apm-4.7.3-usb-i2c-r2-SHA256SUMS.txt)

| 烧录地址<br>Flash offset | 文件<br>File | 大小<br>Size |
| --- | --- | ---: |
| `0x0` | `bootloader/bootloader.bin` | 19,520 B |
| `0x10000` | `partition_table/partition-table.bin` | 3,072 B |
| `0x20000` | `ardupilot.bin` | 1,720,400 B |

请使用同一个包里的三个镜像。整片擦除会清空板上参数和校准，切换前请导出所需数据。烧录后断电重启。命令及 `SERIAL0` 到 `SERIAL7` 的映射见接口说明。[烧录命令、串口映射与 WiFi 连接](../../../src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)

Use the three matching images from the same package. A full-chip erase clears the stored parameters and calibration. Export the settings you need, then power-cycle after flashing. The interface guide gives the flash command and mappings for `SERIAL0` through `SERIAL7`. [Flash command, port mapping and WiFi connection](../../../src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)

## 传感器与验证 / Sensors and validation

- I2C0 和 I2C1 启动时都对 SPL06、BMP280 尝试 `0x76` 和 `0x77`。r2 链接了 15 个 I²C 罗盘后端和 5 个光流后端，`FLOW_TYPE` 出厂为 `0`。<br>Both I2C0 and I2C1 probe SPL06 and BMP280 at `0x76` and `0x77` on startup. r2 links 15 I²C compass backends and 5 optical flow backends. `FLOW_TYPE` defaults to `0`.
- r2 通过驱动与启动探测的静态核验、43 项 spoolfix1 主机回归、19 项软件 I²C 主机回归和三段镜像校验。r2 实板启动、模块识别与读数待测。<br>r2 passed static driver and probe verification, 43 spoolfix1 host checks, 19 software I²C host checks and validation of all three flash images. r2 hardware boot, module detection and readings remain pending. [镜像核验记录 / Build verification](build-verification.json)
- USB 与 WiFi 同时读全 884 项参数、分别重连和电压偏移掉电保存已在 r1 台架验证。<br>Simultaneous USB and WiFi downloads of all 884 parameters, independent reconnects and voltage offset persistence passed on the r1 bench. [I²C 与光流配置 / I²C and optical flow settings](../../../src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)
