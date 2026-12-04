# OpenblESP32S3 — ESP32-S3 有刷飞控

[English](README.md)

OpenblESP32S3 支持 ArduPilot（APM）和 PX4 两条固件线。两者使用同一块板，各有配套的引导、分区布局和参数。

## 固件下载

编译好的固件通过 Release 分发。仓库保留板级源码、构建配置、烧录说明和校验记录。[下载索引](firmware固件/built已编译固件/README.md) · [GitHub Releases](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases) · [Gitee 发行版](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases)

### PX4（N16R8）

| 版本 | 连接方式 | 验证状态 | 烧录说明 |
|---|---|---|---|
| full 带 WiFi | USB、TEL1/TEL2 和 WiFi AP/STA MAVLink | USB 与 WiFi AP 实板检查通过，含桌面 QGC 与多设备手测 | [带 WiFi](firmware固件/built已编译固件/PX4/OpenblESP32S3-full-wifi-v1.16.0-rc1-090e22da/README_zh.md) |
| full 无 WiFi | USB 和 TEL1/TEL2 MAVLink | 编译及静态校验通过，待实板测试 | [无 WiFi](firmware固件/built已编译固件/PX4/OpenblESP32S3-full-nowifi-v1.16.0-rc1-090e22da/README_zh.md) |

两版基于社区 PX4 v1.16.0-rc1，适用 ESP32-S3 N16R8（16 MiB Flash、8 MiB PSRAM）。集成飞行控制与 PWM、传感器与 EKF2、两路 I²C 磁罗盘探测、GPIO2 BAT1 电压校准和 LittleFS 参数存储。参数表共 1,411 项。IMU 积分目标与陀螺发布上限默认 50 Hz，TEL1 使用 TX GPIO21、RX GPIO12。

每个 PX4 包均按整片擦除烧录，写入配套的引导、分区表、应用和空白 LittleFS 参数卷。带 WiFi 版在未解锁台架上通过 USB 和 WiFi AP 同时读全 1,411 项参数并接收遥测。两版的实飞与执行器测试均待完成。[有效源码与构建锁](firmware固件/src编译源代码资料/PX4/README.md) · [台架工具](tools/README.md)

### ArduPilot

- **ArduCopter 4.7.3 USB I²C r2 预览版**在两路 I²C 上探测 SPL06 和 BMP280，加入 15 个 I²C 罗盘后端和 5 个光流后端。交叉编译、静态核验和主机回归通过，r2 待实板测试。[下载与烧录说明](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-usb-i2c-r2/README.md) · [USB、WiFi、串口与传感器配置](firmware固件/src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)
- **ArduCopter 4.7.3 spoolfix1** 修复无电调遥测时的地面怠速放行。43 项主机检查全部通过，待刷板和试飞。应用地址是 `0x20000`。[固件与烧录说明](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md) · [补丁与回归结果](firmware固件/src编译源代码资料/APM/spoolfix1.md)
- **ArduCopter 4.7.0-beta7 spoolfix1** 是保留的已修复测试版。[固件与烧录说明](firmware固件/built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md)

## 板级资料

- APM 板定义与有刷输出默认值。[APM 板级源码](firmware固件/src编译源代码资料/APM/README.md) · [默认参数](firmware固件/src编译源代码资料/APM/esp32s3Openbl/defaults.parm)
- PX4 引脚、分区与 IMU 的移植记录。[移植核查](firmware固件/src编译源代码资料/PX4/s3-bringup.md) · [APM 只读 IMU 探针](firmware固件/src编译源代码资料/PX4/read_imu_id.py)
- `Circuit_diagram电路图/`、`STL图纸/` 和 `PPT/` 为电路图与 PCB、结构图纸和接口配图预留。`param参数/` 为实机验证后的参数预留。
