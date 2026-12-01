# PX4 移植记录 / PX4 port notes

**dual02 双链路台架（2026-12-01）**　N16R8 上的 USB 与 WiFi STA 可同时传输 MAVLink，七项 WiFi 数字设置由 PX4 参数管理，凭据可在按需 Console 中重复编辑。实板已验证双端读写和软件复位后 STA 重连。[固件与中文说明](../../built已编译固件/PX4/OpenblESP32S3-wifi-dual02/README_zh.md)

**dual02 dual-link bench build (2026-12-01).** On N16R8, USB and WiFi STA carry MAVLink concurrently. PX4 parameters hold seven numeric WiFi settings. The on-demand Console lets the operator edit saved credentials. Both links passed parameter reads and writes, and STA rejoined after a software reset. [Firmware and English guide](../../built已编译固件/PX4/OpenblESP32S3-wifi-dual02/README.md)

**传感器目标 `openbl_esp32s3_sensors` 已在本机 N16R8 台架验收（2026-11-28）：16 MB 分区布局配运行期 QIO 引导，MPU-60X0 类 IMU 开机自动启动（500 Hz ODR / 250 Hz 读取、FIFO 溢出 0），EKF2 有 IMU 输入（`attitude: 1`）、平均更新 2670.82 µs，MAVLink 走原生 USB CDC；BMP280/SPL06 气压计驱动已编入并自动探测，本板未装气压计。8 MB PSRAM 可用但本镜像未启用。** [固件包](../../built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md) · [源码与实测记录](sensors/README.md)。无 PWM、无解锁、无电机输出，未试飞。  
**The `openbl_esp32s3_sensors` target passed bench verification on this N16R8 board (2026-11-28): 16 MB partition layout with a runtime-QIO bootloader, the MPU-60X0-class IMU starts automatically at boot (500 Hz ODR / 250 Hz reads, zero FIFO overflows), EKF2 receives IMU data (`attitude: 1`) at 2670.82 µs average, and MAVLink runs on the native USB CDC; the BMP280/SPL06 barometer drivers are compiled in and probed at boot, with no barometer fitted on this unit. The 8 MB PSRAM works but is disabled in this image.** [Firmware package](../../built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md) · [Sources and measurements](sensors/README.md). No PWM, arming or motor output; not flown.

**更早的 [diag1 固件包](../../built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md)已归档并在实板启动：199,248 字节应用、ELF、引导和分区表均已校验，USB 控制台实测出 NSH，HRT 与 IMU 身份读取正常。** [该目标](diag1/README.md)只做 USB 控制台、HRT、uORB 和手动 I²C 身份读取。  
**The earlier [diag1 package](../../built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md) is archived and booted on hardware: its 199,248-byte app, ELF, bootloader and partition table passed verification, NSH was captured on the USB console, and HRT and the IMU identity read worked.** That [target](diag1/README.md) only provides a USB console, HRT, uORB and a manual read-only I²C identity check.

**先看：[S3 移植核查：引脚、分区、IMU 和首个诊断目标](s3-bringup.md)。** 不必先刷 PX4：可以用[只读 IMU 探针](read_imu_id.py)在仍运行 APM 的板上读 `WHO_AM_I`；本项目没有自动连接串口或操作实板。  
**Start with the [S3 port assessment: pins, partitions, IMU and diagnostic target](s3-bringup.md).** The [read-only IMU probe](read_imu_id.py) can identify the sensor while APM is still running; no serial port or flight hardware was accessed as part of this investigation.

## 可复用的起点 / Starting points

- [PX4 1.17 的经典 ESP32 板级配置](https://github.com/PX4/PX4-Autopilot/blob/f65ddce53985f13cd4fa24e7c0d78345b467bf1f/boards/espressif/esp32/default.px4board)面向经典 ESP32，不是 S3 四轴固件。它使用的 [NuttX 版本已有 S3 DevKit 支持](https://github.com/PX4/NuttX/tree/fb2fadf6f599c1406f052db013efd00a2518e72c/boards/xtensa/esp32s3/esp32s3-devkit)。  
  The [classic ESP32 target in PX4 1.17](https://github.com/PX4/PX4-Autopilot/blob/f65ddce53985f13cd4fa24e7c0d78345b467bf1f/boards/espressif/esp32/default.px4board) is not S3 multicopter firmware. Its [pinned NuttX version includes an S3 DevKit BSP](https://github.com/PX4/NuttX/tree/fb2fadf6f599c1406f052db013efd00a2518e72c/boards/xtensa/esp32s3/esp32s3-devkit).
- [社区 S3 v1.16.0-rc1](https://github.com/w2016561536/PX4-Autopilot/releases/tag/v1.16.0-rc1)可作为源码移植起点，不作为本板固件分发。该版本的 [SPI 配置](https://github.com/w2016561536/PX4-Autopilot/blob/v1.16.0-rc1/boards/espressif/esp32s3/src/spi.cpp)把 GPIO1 用作 IMU 片选，GPIO40 用作数据就绪中断。  
  The [community S3 v1.16.0-rc1 port](https://github.com/w2016561536/PX4-Autopilot/releases/tag/v1.16.0-rc1) is a source reference, not an image for this board. Its [SPI table](https://github.com/w2016561536/PX4-Autopilot/blob/v1.16.0-rc1/boards/espressif/esp32s3/src/spi.cpp) uses GPIO1 for IMU chip select and GPIO40 for data ready.

## 验收顺序 / Bring-up milestones

[本板定义](../APM/esp32s3Openbl/hwdef.dat)将 GPIO1 用于电机，IMU 接 I²C0 的 SDA11/SCL10，地址 `0x68`。地址不是芯片型号；三阶段分开验收。  
The [board definition](../APM/esp32s3Openbl/hwdef.dat) uses GPIO1 for a motor and I²C0 SDA11/SCL10 for the IMU at address `0x68`. An address is not a chip identity. The following are separate milestones.

| 阶段<br>Stage | 验收条件<br>Acceptance |
|---|---|
| **diag1：不驱动电机**<br>**Motor-inert diagnostic** | **已通过（2026-11-27）：** 编译并校验 ELF、应用、引导和分区清单后刷入实板，电源断开电机动力，USB 控制台上验证启动横幅、HRT 递增、uORB 状态，并用 `openbl_diag whoami` 读出 `0x75 = 0x68`。**本阶段不发布连续 IMU 样本，也不解锁。**<br>**Passed (2026-11-27):** ELF, app, bootloader and flash manifest were verified and flashed; with motor power disconnected the USB console showed the banner, advancing HRT and uORB status, and `openbl_diag whoami` read `0x75 = 0x68`. **This stage does not stream IMU samples or arm.** |
| **实物 IMU 驱动**<br>**Actual IMU driver** | **速率与丢样已通过（2026-11-28，16 MB 布局）：** MPU-60X0 类芯片按 `WHO_AM_I 0x68` 识别，I²C0 SDA11/SCL10 100 kHz；`mpu9250_i2c status` 为 500 Hz ODR、250 Hz 读取、FIFO 溢出 0，EKF2 以约 100 Hz 消化（平均 2670.82 µs；首次验收 6,729 次无丢样，复跑 6,775 次丢 2 条）。**轴向、安装方向与校准未验证。** BMP280/SPL06 驱动已编入，无气压计时不启动。<br>**Rate and drops passed (2026-11-28, 16 MB layout):** the MPU-60X0-class part is identified by `WHO_AM_I 0x68` on I²C0 SDA11/SCL10 at 100 kHz; `mpu9250_i2c status` shows 500 Hz ODR, 250 Hz reads and zero FIFO overflows, and EKF2 consumes it at ~100 Hz (2670.82 µs average; the first run had 6,729 updates with no missed IMU messages, a re-run missed 2 of 6,775). **Axes, mounting orientation and calibration are unverified.** The BMP280/SPL06 drivers are compiled in and stay idle without a barometer. |
| **姿态与有刷输出**<br>**Attitude and brushed outputs** | 只有前两阶段通过后才引入；先断开电机，用示波器核对上电、未解锁、停机和失联时的引脚波形。<br>Introduce these only after the first two stages pass. Keep motors disconnected and scope the pins at power-on, while disarmed, on stop and on link loss. |
