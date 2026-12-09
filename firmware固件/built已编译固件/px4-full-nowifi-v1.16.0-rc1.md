> 发布页 / Release: [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-full-nowifi-v1.16.0-rc1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/px4-full-nowifi-v1.16.0-rc1)
>
> 本文件描述该版本发布包的内容、烧录方法与注意事项；固件文件不存放在本仓库，请从 Release 下载。文中相对链接指向仓库内的详细说明/验证文件。
> This document describes the release package, its flashing method and notes. The firmware files are not stored in this repository — download them from the release. Relative links point to the detailed documentation/evidence in this repository.

---

# OpenblESP32S3 PX4 full 无 WiFi

[English](PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README.md) · [有效源码与构建锁](../src编译源代码资料/PX4/full-nowifi/README_zh.md)

适用于 ESP32-S3 N16R8（16 MiB Flash、8 MiB PSRAM）。固件集成双核 SMP、传感器与 EKF2、飞行控制与 PWM、两路 I²C（含磁罗盘探测）、BAT1 电池电压、USB MAVLink 和 LittleFS 参数持久化。编译参数表共 1,411 项。

## 烧录

Release 标签 `px4-full-nowifi-v1.16.0-rc1`，附件 `OpenblESP32S3-px4-full-nowifi-v1.16.0-rc1.zip`。解压后先运行 `sha256sum -c SHA256SUMS` 核验文件。选择其中一套包，使用同一套包的四个镜像。

| 地址 | 文件 | 大小 | SHA-256 |
|---|---|---:|---|
| `0x0` | `bootloader-16m-qio.bin` | 22,544 B | `434a975a2b70250758c3f69f2a71485c905e8e9c733df5bbd2c1906ef1d97f20` |
| `0x8000` | `partition-table-16m.bin` | 3,072 B | `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691` |
| `0x10000` | `openbl_esp32s3_nowifi.bin` | 1,347,936 B | `7d631c5169cf0223802e4d6f20c519b1855bce85596dabb97ac716a9ab4e6f7d` |
| `0x410000` | `params-empty-native.bin` | 262,144 B | `19cb8ed91992f660aae91455759e897a37f0f81748b3f467714f57b2c02222fa` |

整片擦除会清空已保存的参数、校准和 WiFi 设置。需要保留的设置请在烧录前备份。整片擦除后，空白 `params-empty-native.bin` 提供固件所需的 LittleFS 参数卷。参数保存到 `/mnt/params/params.txt`。

将 `COMx` 换成飞控串口。以下 esptool 4.x 命令会先整片擦除，再按地址写入四个文件并校验，同时保留原始镜像头。

```sh
python -m esptool --chip esp32s3 --port COMx write_flash --erase-all --flash_mode keep --flash_freq keep --flash_size keep 0x0 bootloader-16m-qio.bin 0x8000 partition-table-16m.bin 0x10000 openbl_esp32s3_nowifi.bin 0x410000 params-empty-native.bin
```

USB-JTAG 烧录完成后断电重启，再在 QGroundControl 连接飞控。[烧录布局](PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/flash-layout.json) · [组件校验清单](PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/SHA256SUMS)

## QGroundControl 与串口

在 QGC 的 **通信链路** 中选择飞控 USB 串口。USB 默认传输 MAVLink，可在 **分析工具 → MAVLink Console** 按需打开命令行。

| 接口 | 板端 TX / RX | 配置 |
|---|---|---|
| TEL1（UART2） | GPIO21 / GPIO12 | `MAV_x_CONFIG=101`，`SER_TEL1_BAUD` 默认 115200 |
| TEL2（UART0） | GPIO43 / GPIO44 | `MAV_x_CONFIG=102`，`SER_TEL2_BAUD` 默认 115200 |
| GPS1（UART1） | GPIO17 / GPIO18 | `GPS_1_CONFIG=201` 运行 GPS，由 `SER_GPS1_BAUD` 设定波特率 |

`x` 取 0、1 或 2。保存串口设置后重启。GPIO2 用于电池 ADC。

无 WiFi 版的构建关闭了 WiFi 与 NuttX 网络栈。表中保留的 `WIFI_*` 参数在此版本不生效。

## BAT1 电压校准与 IMU

| 参数 | 默认值 | 用途 |
|---|---:|---|
| `BAT1_V_DIV` | 11.0 | GPIO2 电压分压系数，范围 1–30 |
| `BAT1_V_OFFSET` | 0 V | 换算到电池端后叠加的偏移，范围 −5 至 +5 V |
| `IMU_GYRO_RATEMAX` | 50 Hz | 陀螺发布上限 |
| `IMU_INTEG_RATE` | 50 Hz | IMU 积分频率目标 |
| `EKF2_PREDICT_US` | 20000 µs | EKF2 预测间隔 |

电池电压（V）= ADC 引脚电压（mV）× 0.001 × `BAT1_V_DIV` + `BAT1_V_OFFSET`。在 MAVLink Console 运行 `openbl_battery status` 查看引脚毫伏值。用万用表测量电池端电压，减去设定的偏移，再除以引脚电压（V），得到新的 `BAT1_V_DIV`。参数每秒刷新，改完即可查看读数。电流和剩余电量显示为未知。

保留 BAT1 的 8 项参数，移除 12 项 `BAT2_*` / `BAT3_*`。IMU 的 50 Hz 设置作用于发布上限和积分目标，驱动原始采样率由驱动配置决定。

## 校验与实测

- 应用、ELF、ROMFS、参数表和 50 Hz 启动默认值已通过静态校验。[镜像校验](PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/evidence/IMAGE-VERIFIED.json) · [BAT1 校验](PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/evidence/BAT1-VERIFIED.json)
- 应用构建于 `Dec  2 2026 11:40:22`。实板启动、串口、参数持久化、电池遥测、执行器与实飞均待验证。
