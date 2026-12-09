> 发布页 / Release: [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/px4-full-wifi-v1.16.0-rc1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/px4-full-wifi-v1.16.0-rc1)
>
> 本文件描述该版本发布包的内容、烧录方法与注意事项；固件文件不存放在本仓库，请从 Release 下载。文中相对链接指向仓库内的详细说明/验证文件。
> This document describes the release package, its flashing method and notes. The firmware files are not stored in this repository — download them from the release. Relative links point to the detailed documentation/evidence in this repository.

---

# OpenblESP32S3 PX4 full 带 WiFi

[English](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/README.md) · [有效源码与构建锁](../src编译源代码资料/PX4/full-wifi/README_zh.md)

适用于 ESP32-S3 N16R8（16 MiB Flash、8 MiB PSRAM）。固件集成双核 SMP、传感器与 EKF2、飞行控制与 PWM、两路 I²C（含磁罗盘探测）、BAT1 电池电压、USB MAVLink 和 LittleFS 参数持久化。编译参数表共 1,411 项。

## 烧录

Release 标签 `px4-full-wifi-v1.16.0-rc1`，附件 `OpenblESP32S3-px4-full-wifi-v1.16.0-rc1.zip`。解压后先运行 `sha256sum -c SHA256SUMS` 核验文件。选择其中一套包，使用同一套包的四个镜像。

| 地址 | 文件 | 大小 | SHA-256 |
|---|---|---:|---|
| `0x0` | `bootloader-16m-qio.bin` | 22,544 B | `434a975a2b70250758c3f69f2a71485c905e8e9c733df5bbd2c1906ef1d97f20` |
| `0x8000` | `partition-table-16m.bin` | 3,072 B | `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691` |
| `0x10000` | `openbl_esp32s3_full.bin` | 1,843,824 B | `609f651b509e60d8ca30c3be77e2320b83438d26b64615c82bee586924e65056` |
| `0x410000` | `params-empty-native.bin` | 262,144 B | `19cb8ed91992f660aae91455759e897a37f0f81748b3f467714f57b2c02222fa` |

整片擦除会清空已保存的参数、校准和 WiFi 设置。需要保留的设置请在烧录前备份。整片擦除后，空白 `params-empty-native.bin` 提供固件所需的 LittleFS 参数卷。参数保存到 `/mnt/params/params.txt`。

将 `COMx` 换成飞控串口。以下 esptool 4.x 命令会先整片擦除，再按地址写入四个文件并校验，同时保留原始镜像头。

```sh
python -m esptool --chip esp32s3 --port COMx write_flash --erase-all --flash_mode keep --flash_freq keep --flash_size keep 0x0 bootloader-16m-qio.bin 0x8000 partition-table-16m.bin 0x10000 openbl_esp32s3_full.bin 0x410000 params-empty-native.bin
```

USB-JTAG 烧录完成后断电重启，再在 QGroundControl 连接飞控。[烧录布局](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/flash-layout.json) · [组件校验清单](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/SHA256SUMS)

## QGroundControl 与串口

在 QGC 的 **通信链路** 中选择飞控 USB 串口。USB 默认传输 MAVLink，可在 **分析工具 → MAVLink Console** 按需打开命令行。

| 接口 | 板端 TX / RX | 配置 |
|---|---|---|
| TEL1（UART2） | GPIO21 / GPIO12 | `MAV_x_CONFIG=101`，`SER_TEL1_BAUD` 默认 115200 |
| TEL2（UART0） | GPIO43 / GPIO44 | `MAV_x_CONFIG=102`，`SER_TEL2_BAUD` 默认 115200 |
| GPS1（UART1） | GPIO17 / GPIO18 | `GPS_1_CONFIG=201` 运行 GPS，由 `SER_GPS1_BAUD` 设定波特率 |

`x` 取 0、1 或 2。保存串口设置后重启。GPIO2 用于电池 ADC。

### WiFi

- `WIFI_AP_AUTO=1` 开机启动 AP。出厂 SSID 为 `openblesp32s3`，密码为 `12345678`。
- 单客户端 AP 默认地址为 `172.29.247.1/24`。客户端默认取得 `172.29.247.2`。板端从 UDP `14556` 向客户端 UDP `14550` 发送 MAVLink，在 QGC 监听 `14550`。
- AP 提供本地链路，无互联网网关和 DNS。Windows 显示「无 Internet」时请保持连接。如果 Windows 切换到其他已保存的网络，可在使用期间关闭该网络的自动连接，或用独立 USB 无线网卡连飞控，让主网卡继续联网。项目维护者怀疑早先的掉线与 Windows 切换网络有关，随后在多台设备上手测通过。那次掉线的触发原因仍未确定。
- 在 MAVLink Console 运行 `openbl_wifi config`，可编辑 AP 或 STA 凭据并保存到板载 Flash。`WIFI_MODE` 的 `0`、`1`、`2` 分别为关闭、STA、AP。需用保存的 STA 模式启动时，将 `WIFI_AP_AUTO` 设为 `0`。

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

- r7 应用（构建于 `Dec  3 2026 13:46:52`）的 ELF、ROMFS、参数表与 50 Hz 默认值均通过静态校验。台架 16 MiB 整片擦写后，四段回读均与原文件一致。[镜像校验](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/evidence/IMAGE-VERIFIED.json) · [BAT1 校验](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/evidence/BAT1-VERIFIED.json) · [烧录记录](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/evidence/FLASH-FULL-ERASE.json)
- 同时连接 USB 和 WiFi AP 时，两路均收到姿态与电池遥测并读全 1,411 项参数，分别耗时 2.750 和 75.047 秒。WiFi 完成 330 秒连续观测，重开 UDP 监听和重新关联 AP 后均再次读全参数。经 WiFi 写入并验证 `BAT1_V_OFFSET`，恢复后由 USB 确认读回原值。[双链路实测记录](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/evidence/WIFI-BENCH.json)
- 桌面 QGroundControl 5.1.5 两轮经 AP 读全 1,411 项参数，分别耗时 65.659 和 67.461 秒。第二轮先重启板卡并隔离 QGC 参数缓存，验证了板端重新传输。项目维护者也反馈在多台设备上手动验证 WiFi 连接通过。[桌面 QGC 实测记录](PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/evidence/QGC-DESKTOP.json)
- 实板检查全程未解锁，实飞与执行器验证待完成。
