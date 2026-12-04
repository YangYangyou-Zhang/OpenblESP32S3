# OpenblESP32S3 · ArduCopter 4.7.3 接口 / Interfaces

当前 `OpenblS3-USB-I2C-r3` 基于 4.7.3 spoolfix1，与 PX4 full 使用相同的硬件 GPIO 接线。r2 起包含 SPL06、第二路 BMP280 探测、I²C 罗盘和光流驱动。USB 和 WiFi 双链路在 r1 上完成台架验证。

The current `OpenblS3-USB-I2C-r3` build is based on 4.7.3 spoolfix1 and uses the same GPIO wiring as PX4 full. SPL06, second-bus BMP280 probing, I²C compasses and optical flow were introduced in r2. USB and WiFi were bench-tested together on r1.

## SERIAL 接口 / SERIAL ports

| 参数端口 / ArduPilot port | 实际接口 / Physical interface | 板端引脚或地址 / Board pins or address | 默认协议与速率 / Default protocol and baud |
| --- | --- | --- | --- |
| `SERIAL0` | UART0 遥测 / UART0 telemetry | TX GPIO43 / RX GPIO44 | MAVLink 2 · 115200 baud |
| `SERIAL1` | WiFi AP | `192.168.4.1:14550/UDP` | MAVLink 2 · UDP |
| `SERIAL2` | UART2 遥测 / UART2 telemetry | TX GPIO21 / RX GPIO12 | MAVLink 2 · 57600 baud |
| `SERIAL3` | UART1 GPS | TX GPIO17 / RX GPIO18 | GPS · 230400 baud |
| `SERIAL5` | 原生 USB CDC / Native USB CDC | VID:PID `303A:1001` · `MI_00` | MAVLink 2 · USB |
| `SERIAL4`、`SERIAL6`、`SERIAL7` | 空槽 / Empty slots | 无板端接口 / No board connection | — |

TX/RX 以飞控为准。接 3.3 V TTL 串口时交叉连接 TX/RX 并共地。上表为 r3 接法。早期 APM r1 和 r2 的 UART1 是 TX `GPIO18`、RX `GPIO17`，升级 r3 时请核对 GPS 接线。使用 UART2 前确认 GPIO21 的引出位置。默认速率参数是 `SERIAL0_BAUD=115`、`SERIAL2_BAUD=57`、`SERIAL3_BAUD=230`。

TX/RX are from the flight controller’s perspective. For 3.3 V TTL, cross TX/RX and share ground. The table shows r3 wiring. Earlier APM r1 and r2 used TX `GPIO18` and RX `GPIO17` for UART1. Check GPS wiring when upgrading to r3. Confirm the GPIO21 breakout before using UART2. The default baud parameters are `SERIAL0_BAUD=115`, `SERIAL2_BAUD=57` and `SERIAL3_BAUD=230`.

Windows 枚举的 COM 号可能变化。台架上 `MI_00` 是地面站使用的 COM64 数据口，`MI_02` 是同一芯片的 COM65 JTAG 接口。USB CDC 的波特率设置不改变实际 USB 传输速率。若保存过的参数禁用了 `SERIAL5_PROTOCOL`，可通过 WiFi 将它设为 `2` 后重启。默认 MAVLink 实例按 `SERIAL0`、`SERIAL1`、`SERIAL2`、`SERIAL5` 排序。修改协议可能影响 `MAVn_*` 编号。

Windows can assign different COM numbers on enumeration. On the bench, `MI_00` is the COM64 data port for the ground station, and `MI_02` is the COM65 JTAG interface on the same chip. USB CDC baud settings leave the actual USB link rate unchanged. If saved parameters disable `SERIAL5_PROTOCOL`, set it to `2` over WiFi and reboot. The default MAVLink instance order is `SERIAL0`, `SERIAL1`, `SERIAL2`, `SERIAL5`. Protocol changes can shift the `MAVn_*` instance numbers.

## WiFi UDP

连接飞控的 WiFi AP，出厂 SSID 和密码均为 `ardupilot123`。飞控监听 `192.168.4.1:14550/UDP`，并向 `192.168.4.255:14550` 广播。QGroundControl 可用自动 UDP 发现，也可添加监听端口为 `14550` 的 UDP 链路。Mission Planner 选择 UDP，本地端口填 `14550`。

Join the flight controller’s WiFi AP. The factory SSID and password are both `ardupilot123`. The board listens on `192.168.4.1:14550/UDP` and broadcasts to `192.168.4.255:14550`. Use automatic UDP discovery or add a UDP link listening on `14550` in QGroundControl. In Mission Planner, choose UDP with local port `14550`.

## 电压校准 / Voltage calibration

电压输入为 GPIO2（ADC1_CH1）。新参数区默认 `BATT_MONITOR=3`、`BATT_VOLT_PIN=2`、`BATT_VOLT_MULT=1.0`、`BATT_VLT_OFFSET=0`。用万用表在电池分压器输入端测量。固件按 `(GPIO2 电压 × 11 − BATT_VLT_OFFSET) × BATT_VOLT_MULT` 计算电池电压。偏移为零时，可按 `新倍率 = 原倍率 × 万用表读数 ÷ 地面站读数` 校正。保存过的校准值优先。使用电池前按实际节数核对 `BATT_LOW_VOLT` 等阈值。

The voltage input is GPIO2 (ADC1_CH1). Fresh parameters default to `BATT_MONITOR=3`, `BATT_VOLT_PIN=2`, `BATT_VOLT_MULT=1.0` and `BATT_VLT_OFFSET=0`. Measure at the battery-side input of the divider. The firmware computes pack voltage as `(GPIO2 voltage × 11 − BATT_VLT_OFFSET) × BATT_VOLT_MULT`. With zero offset, multiply the old multiplier by the meter reading divided by the ground station reading. Saved calibration values take precedence. Check thresholds such as `BATT_LOW_VOLT` against the actual cell count before using the battery.

## I²C 传感器（r2、r3） / I²C sensors (r2 and r3)

| 总线 / Bus | 引脚 / Pins | 控制方式 / Controller | 频率 / Clock |
| --- | --- | --- | --- |
| I2C0（内部 / Internal） | SDA GPIO11 / SCL GPIO10 | 软件 I²C / Software I²C | 400 kHz |
| I2C1（外部 / External） | SDA GPIO40 / SCL GPIO41 | 硬件 I²C / Hardware I²C | 100 kHz |

**气压计 / Barometers**

两条总线启动时都尝试 BMP280 和 SPL06，每种芯片都检查 `0x76`、`0x77`。驱动核对芯片 ID，前端按总线与地址去重，最多登记三个气压计。无气压计的启动路径仍适用。两块设备若使用同一地址，应通过地址选择脚或不同总线隔离。

On startup, both buses try BMP280 and SPL06 at each of `0x76` and `0x77`. The drivers check the chip ID, and the frontend registers up to three barometers, deduplicated by bus and address. The board can start with no barometer. Use the address pins or separate buses for devices with the same address.

**罗盘 / Compasses**

两条总线按各驱动支持的地址探测 I²C 罗盘。板定义补充了 QMC5883L/P、IIS2MDC/LIS2MDL、MMC5983MA 和 BMM150 的内部总线探测，以及 AK8963、MAG3110 的直连探测。使用 `COMPASS_DISBLMSK` 可按驱动屏蔽探测。

Both buses probe I²C compasses at the addresses supported by each driver. The board definition adds internal-bus probes for QMC5883L/P, IIS2MDC/LIS2MDL, MMC5983MA and BMM150, plus probes for directly connected AK8963 and MAG3110. `COMPASS_DISBLMSK` can suppress individual drivers.

| 厂商 / Vendor | 驱动覆盖 / Supported chips |
| --- | --- |
| Honeywell | HMC5883L（HMC5843 驱动 / HMC5843 driver） |
| QST | QMC5883L、QMC5883P |
| iSentek | IST8308、IST8310 |
| ST | LIS3MDL、IIS2MDC、LIS2MDL |
| AKM | AK09915、AK09916、AK09918、直连 AK8963 / Direct AK8963 |
| MEMSIC | MMC3416、MMC5983MA |
| PNI | RM3100 |
| Bosch | BMM150、BMM350 |
| NXP / Freescale | MAG3110 |

## 光流（r2、r3） / Optical flow (r2 and r3)

出厂 `FLOW_TYPE=0`。接入模块后选择下表类型并重启。需要 UART 的模块可使用 `SERIAL2` 或 `SERIAL3`，将对应端口从原先的遥测或 GPS 协议改为模块协议。

`FLOW_TYPE=0` is the factory default. Select the module type below and reboot. For UART modules, set `SERIAL2` or `SERIAL3` to the module protocol in place of that port’s telemetry or GPS protocol.

| `FLOW_TYPE` | 模块 / Backend | 接法或参数 / Connection or parameter |
| --- | --- | --- |
| `1` | PX4Flow | I2C1，默认地址 `0x42`，`FLOW_ADDR` 为地址偏移 / I2C1 at `0x42` by default, with `FLOW_ADDR` as the address offset |
| `4` | CXOF | UART · `SERIALx_PROTOCOL=18` · 19200 baud |
| `5` | MAVLink | MAVLink `OPTICAL_FLOW`（消息 / message `100`） |
| `7` | MSP | UART · `SERIALx_PROTOCOL=32` · MSP2 `0x1F02` |
| `8` | UPFLOW | UART · `SERIALx_PROTOCOL=18` · 19200 baud |

## 构建 / Build

使用独立的 ArduPilot 和 ESP-IDF 源码树。ArduPilot 固定为 `d9c5097c3d8333435712ffed86bca8ce00c4bb46`，ESP-IDF 固定为 `cc3203dc4f087ab41b434afff1ed7520c6d90993`（5.3.1），Xtensa GCC 为 `esp-13.2.0_20240530`（13.2.0）。按固件包中的 `source-revisions.json` 补齐依赖，并在每次构建前激活对应源码树的 IDF 工具链。

Use separate ArduPilot and ESP-IDF source trees. ArduPilot is pinned to `d9c5097c3d8333435712ffed86bca8ce00c4bb46`, ESP-IDF to `cc3203dc4f087ab41b434afff1ed7520c6d90993` (5.3.1), and Xtensa GCC to `esp-13.2.0_20240530` (13.2.0). Populate the dependencies listed in the package’s `source-revisions.json` and activate the IDF toolchain for each tree before building.

```bash
JOBS=16 bash build.sh /path/to/ardupilot-r3 i2c-r3
JOBS=16 bash build.sh /path/to/ardupilot-r2 i2c-r2
JOBS=16 bash build.sh /path/to/ardupilot-r1
```

脚本复用 spoolfix1、有刷默认值、本板 USB 驱动及 IDF USB 分配检查补丁。r2 起启用传感器并修正软件 I²C 的错误返回、STOP 和重复 START。r3 的板级补丁将 UART1 定义为 TX `GPIO17`、RX `GPIO18`。各版本关闭应用日志通道，让 USB 和 UART0 用于协议通信。产物在各自源码树的 `build/esp32s3Openbl/esp-idf_build/`。[r3 板级补丁](i2c-r3/board.patch)

The script reuses the spoolfix1, brushed defaults, board USB driver and IDF USB allocation patches. r2 introduced sensor support and fixes for software I²C error reporting, STOP and repeated START. The r3 board patch sets UART1 to TX `GPIO17` and RX `GPIO18`. The builds disable application consoles so USB and UART0 can carry protocol data. Outputs are under `build/esp32s3Openbl/esp-idf_build/` in each source tree. [r3 board patch](i2c-r3/board.patch)

## 验证 / Validation

r1 实板上，USB 和 WiFi UDP 同时传输，两路都完整读取 884 项参数，并验证了跨链路改参、分别重连和电压偏移掉电保存。台架保持未解锁，已核对两路油门和俯仰输入。三个 UART 的外部双向收发、万用表对照和解锁后的电机输出仍待实测。

On the r1 board, USB and WiFi UDP operated simultaneously and each retrieved all 884 parameters. Cross-link parameter writes, independent reconnects and voltage offset persistence were checked. Throttle and pitch inputs were verified over both links with the board disarmed. External bidirectional tests for the three UARTs, meter comparison and armed motor output remain pending.

r3 已通过交叉编译、驱动和启动探测静态核验、43 项 spoolfix1 主机回归及 19 项软件 I²C 主机回归。镜像中的 UART、I²C、ADC 和 PWM 引脚与两版 PX4 full 的板级配置一致。r3 的实板启动、GPS 收发、模块识别和读数待测。包内 `build-verification.json` 记录核验结果，`SHA256SUMS` 用于解压后校验。

r3 passed cross-compilation, static driver and startup probe verification, 43 spoolfix1 host checks and 19 software I²C host checks. The image’s UART, I²C, ADC and PWM pin assignments match both PX4 full builds. r3 hardware boot, GPS traffic, module detection and readings remain pending. The package contains `build-verification.json` and `SHA256SUMS` for verification.

## 整片烧录 / Full-chip installation

按候选包清单配对三个镜像。切换固件前导出原板参数与校准。整片擦除会清空板上参数，烧录后进行一次断电重启。

Use the three matching images from the candidate package and its manifest. Export parameters and calibration before switching firmware. Whole-chip erase clears the stored settings. Power-cycle the board after flashing.

| 地址 / Offset | 文件 / File |
| --- | --- |
| `0x0` | `bootloader/bootloader.bin` |
| `0x10000` | `partition_table/partition-table.bin` |
| `0x20000` | `ardupilot.bin` |

从解压后的烧录目录使用 esptool 4.x，`COMx` 替换成该板的 CDC 数据口。

Run esptool 4.x from the extracted flash directory, substituting the board’s CDC data port for `COMx`.

```powershell
python -m esptool --chip esp32s3 --port COMx write_flash --erase-all '@flash_args'
```
