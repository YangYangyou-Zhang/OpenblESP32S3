# OpenblESP32S3 — ESP32-S3 有刷飞控

[English](README.md)

OpenblESP32S3 支持 ArduPilot（APM）和 PX4 两条固件线。两者使用同一块板，各有配套的引导、分区布局和参数。

## 接线与引脚

下表适用于 ArduCopter 4.7.3 USB I²C r3，以及 PX4 v1.16.0-rc1 的 full 带 WiFi 和无 WiFi 版。两套固件的已用接口采用相同的 GPIO 接线。排针顺序和 GPIO21 的引出位置请按板版号核对。

### 遥测与 GPS 串口

| 接口 | 飞控 TX | 飞控 RX | APM | PX4 |
|---|---|---|---|---|
| UART2 | `GPIO21` | `GPIO12` | `SERIAL2`，MAVLink 2 默认 57600 baud | TEL1（TELEM1），`MAV_x_CONFIG=101` |
| UART0 | `GPIO43` | `GPIO44` | `SERIAL0`，MAVLink 2 默认 115200 baud | TEL2（TELEM2），`MAV_x_CONFIG=102` |
| UART1（GPS） | `GPIO17` | `GPIO18` | `SERIAL3`，GPS 默认 230400 baud | GPS1，`GPS_1_CONFIG=201` |

UART 使用 3.3 V TTL 信号，飞控 TX 接模块 RX，飞控 RX 接模块 TX，并共地。APM 的 `SERIAL4`、`SERIAL6`、`SERIAL7` 为空槽。早期 APM r1 和 r2 的 UART1 是 TX `GPIO18`、RX `GPIO17`，升级 r3 时请按表核对 GPS 接线。[APM 串口与协议配置](firmware固件/src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)

### USB 与 WiFi

| 接口 | 信号与 GPIO | APM | PX4 |
|---|---|---|---|
| 原生 USB | D− `GPIO19`，D+ `GPIO20` | `SERIAL5`，MAVLink 2 | USB MAVLink |
| WiFi | 板载无线 | `SERIAL1`，UDP `14550` | full 带 WiFi 版支持 AP/STA MAVLink |

### I²C 传感器接口

| SDA | SCL | APM 总线 | PX4 总线 | 传感器 |
|---|---|---|---|---|
| `GPIO11` | `GPIO10` | I2C0，内部总线，软件 I²C，400 kHz | Bus 1（`-b 1`），内部硬件 I2C0 | 板载 MPU-60X0 类 IMU（地址 `0x68`），也可按固件配置探测气压计和罗盘 |
| `GPIO40` | `GPIO41` | I2C1，外部硬件 I²C，100 kHz | Bus 2（`-b 2`），外部硬件 I2C1 | 外接气压计和罗盘。APM r2/r3 也支持 PX4Flow，默认地址 `0x42` |

台架已确认板载 IMU。外接模块的 SDA 接 SDA，SCL 接 SCL，并共地。[板载 IMU 实测记录](firmware固件/src编译源代码资料/PX4/s3-bringup.md#L10)

- **APM r2/r3** 在两路总线上探测 BMP280 和 SPL06，各尝试 `0x76`、`0x77`，并探测 QMC5883L/P、HMC5883L 等 I²C 罗盘。PX4Flow 接外部 I2C1，设 `FLOW_TYPE=1` 后重启。**APM r1** 的 I²C 气压计探测在 I2C0，型号为 BMP280，地址为 `0x76`、`0x77`。[APM 完整传感器列表与光流配置](firmware固件/src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)
- **PX4 full 两版**在 Bus 1 和 Bus 2 上启动气压计探测，覆盖 `0x76`、`0x77` 的 BMP280、SPL06、MS5611 和 BMP388。两路也探测 QMC5883L、HMC5883、IST8310、LIS3MDL、RM3100 和 AK8963 罗盘。[PX4 启动探测](firmware固件/src编译源代码资料/PX4/full-wifi/overlay/ROMFS/openbl_esp32s3_full/init.d/rcS#L48) · [PX4 总线定义](firmware固件/src编译源代码资料/PX4/full-wifi/overlay/boards/openbl/esp32s3/src/board_config.h#L56)

### 电池电压 ADC

| 信号 | GPIO | ADC 通道 | APM | PX4 |
|---|---|---|---|---|
| 电池分压后的模拟电压 | `GPIO2` | `ADC1_CH1` | `BATT_VOLT_PIN=2`，用 `BATT_VOLT_MULT` 和 `BATT_VLT_OFFSET` 校准 | BAT1，用 `BAT1_V_DIV` 和 `BAT1_V_OFFSET` 校准 |

### PWM 输出

| 输出通道 | GPIO | APM 功能参数 | PX4 输出及功能参数 |
|---|---|---|---|
| 1 | `GPIO1` | `SERVO1_FUNCTION` | MAIN1 · `PWM_MAIN_FUNC1` |
| 2 | `GPIO3` | `SERVO2_FUNCTION` | MAIN2 · `PWM_MAIN_FUNC2` |
| 3 | `GPIO4` | `SERVO3_FUNCTION` | MAIN3 · `PWM_MAIN_FUNC3` |
| 4 | `GPIO5` | `SERVO4_FUNCTION` | MAIN4 · `PWM_MAIN_FUNC4` |
| 5 | `GPIO6` | `SERVO5_FUNCTION` | MAIN5 · `PWM_MAIN_FUNC5` |
| 6 | `GPIO7` | `SERVO6_FUNCTION` | MAIN6 · `PWM_MAIN_FUNC6` |
| 7 | `GPIO8` | `SERVO7_FUNCTION` | MAIN7 · `PWM_MAIN_FUNC7` |
| 8 | `GPIO9` | `SERVO8_FUNCTION` | MAIN8 · `PWM_MAIN_FUNC8` |

电机编号由各输出通道的功能参数分配。[APM 输出定义](firmware固件/src编译源代码资料/APM/esp32s3Openbl/hwdef.dat#L34) · [PX4 输出定义](firmware固件/src编译源代码资料/PX4/full-wifi/overlay/boards/openbl/esp32s3/src/timer_config.cpp#L34)

### 其他接口

| 接口 | APM | PX4 |
|---|---|---|
| 遥控接收机 RCIN | `GPIO14` 为 RMT RX 预留，RC 解码关闭 | 未分配 |
| 板级状态灯 | 未分配 | 未分配 |
| SPI 外设、SD 卡 | 未分配 | 未分配 |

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

- **ArduCopter 4.7.3 USB I²C r3 预览版**与 PX4 使用相同的 GPIO 接线，GPS 为 TX `GPIO17`、RX `GPIO18`。两路 I²C 均探测 SPL06 和 BMP280，另含 15 个 I²C 罗盘后端和 5 个光流后端。交叉编译、静态核验和主机回归通过，r3 待实板测试。[下载与烧录说明](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-usb-i2c-r3/README.md) · [USB、WiFi、串口与传感器配置](firmware固件/src编译源代码资料/APM/releases/4.7.3/interfaces/README.md)
- **ArduCopter 4.7.3 spoolfix1** 修复无电调遥测时的地面怠速放行。43 项主机检查全部通过，待刷板和试飞。应用地址是 `0x20000`。[固件与烧录说明](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md) · [补丁与回归结果](firmware固件/src编译源代码资料/APM/spoolfix1.md)
- **ArduCopter 4.7.0-beta7 spoolfix1** 是保留的已修复测试版。[固件与烧录说明](firmware固件/built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md)

## 板级资料

- APM 板定义与有刷输出默认值。[APM 板级源码](firmware固件/src编译源代码资料/APM/README.md) · [默认参数](firmware固件/src编译源代码资料/APM/esp32s3Openbl/defaults.parm)
- PX4 引脚、分区与 IMU 的移植记录。[移植核查](firmware固件/src编译源代码资料/PX4/s3-bringup.md) · [APM 只读 IMU 探针](firmware固件/src编译源代码资料/PX4/read_imu_id.py)
- `Circuit_diagram电路图/`、`STL图纸/` 和 `PPT/` 为电路图与 PCB、结构图纸和接口配图预留。`param参数/` 为实机验证后的参数预留。
