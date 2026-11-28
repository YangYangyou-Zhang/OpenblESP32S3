# OpenblESP32S3 — ESP32-S3 有刷飞控

[English](README.md)

本项目沿用 OpenblH743 的资料目录，只保留 **ArduPilot（APM）** 和 **PX4** 两条固件线。它们面向同一块 ESP32-S3 板，但固件、参数和烧录布局不能互换。

## 固件状态

- **ArduPilot：** 新的台架验证使用 [ArduCopter 4.7.3 · spoolfix1 固件与烧录说明](firmware固件/built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md)。这是基于[官方 4.7.3 标签](firmware固件/src编译源代码资料/APM/releases/4.7.3/README.md)的 Openbl 定制版。**修的是地面怠速放行，不是姿态解算或混控算法**：旧代码在无电调遥测时没有执行起飞检查，电机一直收到相同的怠速命令。见[根因、补丁位置与验证结果](firmware固件/src编译源代码资料/APM/spoolfix1.md)。43/43 项主机检查通过，**未刷板、未试飞**。应用地址是 `0x20000`，不是 `0x0`。
- **旧版归档：** 仅保留[已修复的 4.7.0-beta7](firmware固件/built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md)。未修复镜像不分发，修复前的回归记录仍可查阅。
- **PX4：** 官方 v1.18.0 无本板 S3 目标，社区 S3 的引脚、分区和默认机架均不匹配。已整理[移植核查](firmware固件/src编译源代码资料/PX4/s3-bringup.md)，并提供可在 APM 下使用的[只读 IMU 探针](firmware固件/src编译源代码资料/PX4/read_imu_id.py)。当前台架镜像为面向 N16R8 模组（16 MB flash）的 [Openbl PX4 sensors 固件包](firmware固件/built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md)：16 MB 分区布局配运行期 QIO 引导；开机自动启动 MAVLink、sensors、commander 与 MPU-60X0 类 IMU（500 Hz ODR / 250 Hz 读取，FIFO 溢出 0），EKF2 有姿态输出，平均更新 2670.82 µs；BMP280/SPL06 气压计驱动已编入，本板未装气压计；8 MB PSRAM 可用但保持关闭（放进系统堆会使 EKF 慢一倍）。**不驱动电机，未试飞。** 引导、分区表和应用要一起刷；更早的 [diag1 固件包](firmware固件/built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md)仍按 4 MB 布局归档。用 USB-JTAG 刷完后必须断电重启一次才会启动应用。

## 资料位置

- [板级源码](firmware固件/src编译源代码资料/)：APM 板定义和[有刷输出默认值说明](firmware固件/src编译源代码资料/APM/README.md)；PX4 参考资料和首轮台架验证目标。
- [已编译固件](firmware固件/built已编译固件/)：APM 保留已修复的 4.7.3 和 4.7.0-beta7；PX4 单独归档 Openbl `sensors` 和 `diag1` 的分段镜像、ELF、地址清单和校验记录。`sensors`/`gcs` 目标的源码、16 MB 引导工程、构建补丁与校验清单见 [PX4/sensors](firmware固件/src编译源代码资料/PX4/sensors/README.md)。
- [电路图与 PCB](Circuit_diagram电路图/)、[结构图纸](STL图纸/)、[接口图与配图](PPT/)：为本板预留，未混入 H743 资料。
- [参数包](param参数/)：用于后续实机参数；当前 APM 编译默认值以板定义旁的 [defaults.parm](firmware固件/src编译源代码资料/APM/esp32s3Openbl/defaults.parm) 为准。

## 当前台架状态（2026-11-29，尚未打包进已编译固件目录）

在 `PX4/sensors`（N16R8、16 MB）基础上的台架构建，源码在编译服务器，产物在台架工作区；本版尚未替换[已编译固件](firmware固件/built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md)中的交付镜像。

- **参数持久化（已实板验证）：** 在 16 MB 分区表的 `params` 分区（`0x410000`，256 KB）上挂 LittleFS，PX4 参数整表存为一个文件 `params.txt`（`param_set_default_file` + `param_load_default`，开机自动加载、修改自动保存）。实测：`param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → 复位 → 读回 `2.7500`。机架 `SYS_AUTOSTART`、传感器校准等参数因此可跨重启保留。
- **PWM 双模式：** `PWM_MAIN_TIM0/TIM1` 选择输出模式——50/100/200/400 Hz 为 1–2 ms 电调脉冲（无刷），>400 Hz（默认 16000）为 0–100% 占空比（有刷直驱），8 路 GPIO1/3/4/5/6/7/8/9 共用同一映射。运行期改频率需冷启动。
- **机架与自定义混控：** `airframes/4099_custom` 模板与 rcS 分支；`SYS_AUTOSTART` 等参数现在可持久化。
- **WiFi（进行中，暂停）：** NuttX 12.10 的 ESP32-S3 WiFi 端口可与 HAL 二进制库编译链接，`wlan0` 网卡注册、静态 IP、`wapi show` 均正常；但发起关联（STA）或启动 SoftAP 时，供应商库内部会 100% 占用 CPU 不返回。已排除 PHY 使能（跳过 PLL 跟踪后正常）、网卡注册、WAPI 工具与 IP 配置，判断为该 NuttX 端口与 HAL 5.1.c 供应商库的兼容性问题，后续需对齐 HAL 版本或改用外挂 WiFi 模块。AP 模式问题同上。
- **地面站有线转发：** 台架工具 `mavlink_udp_bridge.py` 将 USB CDC 的 MAVLink 转发到本机 UDP 14550，QGC 以 UDP 链路连接即可手动测试。
