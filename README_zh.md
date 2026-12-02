# OpenblESP32S3 — ESP32-S3 有刷飞控

[English](README.md)

本项目沿用 OpenblH743 的资料目录，只保留 **ArduPilot（APM）** 和 **PX4** 两条固件线。它们面向同一块 ESP32-S3 板，但固件、参数和烧录布局不能互换。

## USB 与 WiFi 双 MAVLink 台架版 · dual02

2026-12-01 已在 N16R8 台架板上验证两条链路同时运行。QGroundControl 可以直接选择板子的 USB 串口，也可以在同一无线局域网监听 UDP `14550`。两路都读全了 231 项已使用参数，并收到了姿态和电池电压。该应用按需启动 MAVLink Console，无解锁和执行器输出。实板验收使用自动化客户端验证 QGC 协议。[固件、连接方法与实测结果](firmware固件/built已编译固件/PX4/OpenblESP32S3-wifi-dual02/README_zh.md)

## USB 与 WiFi 双 MAVLink 全功能台架版 · full

2026-12-01 在 N16R8 台架板验证。把 `sensors` 与 `dual02` 合到同一个应用：sensors/EKF2、混控与控制链、8 路有刷 PWM、GPIO2 电池电压、两路 I2C（含磁罗盘）探测、WiFi AP/STA 与手动凭据编辑、USB 与 WiFi 双 MAVLink、LittleFS 持久化，并导出完整 1420 项已使用参数。USB 只传输 MAVLink，不保留常驻启动日志控制台；出厂 AP `openblesp32s3` / `12345678` 由 `WIFI_AP_AUTO=1` 开机自启。台架上两链路各读全 1420 项参数并收到姿态与电池遥测；手动 AP 保存与三次软件复位后的 AP/参数持久化均通过。**未试飞、未解锁，未驱动执行器；满栈 CPU 接近饱和，没有可承诺的飞行余量。** [固件、连接方法与实测结果](firmware固件/built已编译固件/PX4/OpenblESP32S3-full-v1.16.0-rc1-090e22da/README_zh.md)

## 固件状态

编译好的镜像以 Release 附件发布，**不入 git**——克隆本仓库只会得到源码与文档。下载：[GitHub Releases](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases) · [Gitee 发行版](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases)。各版本索引见 [firmware固件/built已编译固件/README.md](firmware固件/built已编译固件/README.md)。

- **ArduPilot：** 新的台架验证使用 [ArduCopter 4.7.3 · spoolfix1 固件与烧录说明](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md)。这是基于[官方 4.7.3 标签](firmware固件/src编译源代码资料/APM/releases/4.7.3/README.md)的 Openbl 定制版。**修的是地面怠速放行，不是姿态解算或混控算法**：旧代码在无电调遥测时没有执行起飞检查，电机一直收到相同的怠速命令。见[根因、补丁位置与验证结果](firmware固件/src编译源代码资料/APM/spoolfix1.md)。43/43 项主机检查通过，**未刷板、未试飞**。应用地址是 `0x20000`，不是 `0x0`。
- **旧版归档：** 仅保留[已修复的 4.7.0-beta7](firmware固件/built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md)。未修复镜像不分发，修复前的回归记录仍可查阅。
- **PX4：** 官方 v1.18.0 无本板 S3 目标，社区 S3 的引脚、分区和默认机架均不匹配。已整理[移植核查](firmware固件/src编译源代码资料/PX4/s3-bringup.md)，并提供可在 APM 下使用的[只读 IMU 探针](firmware固件/src编译源代码资料/PX4/read_imu_id.py)。独立的传感器固件为面向 N16R8 模组（16 MB flash）的 [Openbl PX4 sensors 固件包](firmware固件/built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md)：16 MB 分区布局配运行期 QIO 引导；参数存 `params` 分区的 LittleFS（整表一个文件，跨重启保留）；开机自动启动 MAVLink（USB CDC 与 UART2/TEL1）、sensors、commander 与 MPU-60X0 类 IMU（500 Hz ODR / 250 Hz 读取，FIFO 溢出 0），EKF2 以 50 Hz 预测输出姿态（双核 SMP）；BMP280/SPL06 气压计驱动已编入，本板未装气压计；8 MB PSRAM 可用但保持关闭（放进系统堆会使 EKF 慢一倍）。**不具备飞行能力，未试飞。** 引导、分区表和应用要一起刷，从上一版 16 MB 包升级只刷应用即可；更早的 [diag1 固件包](firmware固件/built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md)仍按 4 MB 布局归档。把 sensors 与 dual02 合并的全功能台架版见 [Openbl PX4 full 固件包](firmware固件/built已编译固件/PX4/OpenblESP32S3-full-v1.16.0-rc1-090e22da/README.md)。用 USB-JTAG 刷完后必须断电重启一次才会启动应用。

## 资料位置

- [板级源码](firmware固件/src编译源代码资料/)：APM 板定义和[有刷输出默认值说明](firmware固件/src编译源代码资料/APM/README.md)；PX4 参考资料和首轮台架验证目标。
- [已编译固件](firmware固件/built已编译固件/)：各版本的说明与校验记录；二进制本身作为 Release 附件发布。APM 保留已修复的 4.7.3 和 4.7.0-beta7；PX4 的 `dual02` 提供经实板回读的应用、双链路记录和[有效源码与构建配置](firmware固件/src编译源代码资料/PX4/wifi-dual02/README_zh.md)；`full` 提供合并后的全功能应用、双链路与复位记录，以及[有效源码、配置和构建锁](firmware固件/src编译源代码资料/PX4/full/README_zh.md)。`sensors` 和 `diag1` 分别归档分段镜像、ELF、地址清单和校验记录。`sensors`/`gcs` 目标的源码、16 MB 引导工程、构建补丁与校验清单见 [PX4/sensors](firmware固件/src编译源代码资料/PX4/sensors/README.md)。
- `Circuit_diagram电路图/`、`STL图纸/` 和 `PPT/` 为本板的电路图与 PCB、结构图纸和接口配图预留。
- `param参数/` 为后续实机参数预留。当前 APM 编译默认值随板定义归档。[defaults.parm](firmware固件/src编译源代码资料/APM/esp32s3Openbl/defaults.parm)

## sensors 固件实测记录（2026-11-29）

以下结果对应[已编译固件](firmware固件/built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md)中的这一版（N16R8、16 MB），源码归档在 [PX4/sensors](firmware固件/src编译源代码资料/PX4/sensors/README.md)。

- **参数持久化（已实板验证）：** 在 16 MB 分区表的 `params` 分区（`0x410000`，256 KB）上挂 LittleFS，PX4 参数整表存为一个文件 `params.txt`（`param_set_default_file` + `param_load_default`，开机自动加载、修改自动保存）。实测：`param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → 复位 → 读回 `2.7500`；应用重刷后仍保留。机架 `SYS_AUTOSTART`、传感器校准等参数因此可跨重启保留。
- **PWM 双模式：** `PWM_MAIN_TIM0/TIM1` 选择输出模式——50/100/200/400 Hz 为 1–2 ms 电调脉冲（无刷），>400 Hz（默认 16000）为 0–100% 占空比（有刷直驱），8 路 GPIO1/3/4/5/6/7/8/9 共用同一映射。运行期改频率需冷启动。
- **机架与自定义混控：** `airframes/4099_custom` 模板与 rcS 分支；`SYS_AUTOSTART`（4001/6001/8001/11001/12001/4099）等参数保存后持久。
- **串口与 MAVLink 实例：** UART2 作为 PX4 串口 TEL1（`/dev/ttyS2`，TX=GPIO2 / RX=GPIO12，115200 8N1）；UART0 也可选为 TEL2（`MAV_x_CONFIG=102`），选中时 rcS 在启动末尾启动实例并结束 NSH 控制台会话、把串口让出来（默认不选，控制台照旧）。rcS 按 `MAV_0/1/2_CONFIG` 起实例（0 关闭、101 TELEM 1、102 TELEM 2 = UART0、201 GPS 1），地面站“串口”页可以配置实例与波特率，GPS 口（`SER_GPS1_BAUD`）同样可调。默认 `MAV_0_CONFIG=101`，上电即有一路 MAVLink 跑在 TEL1 上；USB CDC 实例独立、始终运行。
- **`SYS_AUTOCONFIG`：** rcS 现在会读取它，因此该参数会导出给 QGC（“缺少参数”告警消失）；置 1 并重启时执行上游的 `param reset_all`（保留校准与机架）。
- **双核 SMP：** `CONFIG_SMP=y`，两核。`ps` 可见两个 idle 任务、任务分布两核。配套改动：`print_load.cpp`（`TSTATE_TASK_ASSIGNED`）、`cpuload.cpp`（按核折叠 idle + SMP note 钩子）、`LoadMon.cpp`（墙钟并按 NCPUS 归一）；`openbl_diag cpu` 可打印每核 idle 计数。`top` 实测：EKF/控制器让两核各约 85% 忙（单核镜像 `wq:INS0` 35%、`wq:rate_ctrl` 13%；SMP 48%/34%/27%），`ekf2 stop` 后 cpuload≈0.1。**本端口 `cpuload` 主题只有相对意义。**
- **CPU：** EKF 预测频率默认 50 Hz（`EKF2_PREDICT_US 20000`）。旧文档的“约 25%”来自单 idle 计量口径，不能当作余量。
- **11 月 29 日的 WiFi 原型。** 初始化 RT timer 后已能扫描 AP，当时的测试仍未完成 STA 关联。12 月 1 日的独立 dual02 台架版已验证 STA 关联、双向 MAVLink 和软件重启重连，入口见页首。
- **地面站有线转发：** [tools/mavlink_udp_bridge.py](tools/README.md) 将 USB CDC 的 MAVLink 转发到本机 UDP 14550，QGC 以 UDP 链路连接即可手动测试。
