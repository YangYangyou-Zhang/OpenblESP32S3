# OpenblESP32S3 · PX4 sensors（含 gcs 目标）

**阶段：`openbl_esp32s3_sensors` 已编译、刷入本机 N16R8 台架板并实测（2026-11-29 版）。** 16 MB 分区布局配运行期 QIO 引导；参数存在 `params` 分区（0x410000，256 KB）上的 LittleFS 里，整张表一个 BSON 文件，保存/复位/读回与应用重刷后保留均已实测；新增 UART2 作为 PX4 串口 TEL1（`/dev/ttyS2`，TX=GPIO2 / RX=GPIO12，115200 8N1），rcS 按 `MAV_0/1/2_CONFIG` 起 MAVLink 实例（默认 `MAV_0_CONFIG=101` 让 TEL1 上电即运行，USB CDC 实例独立且始终运行）；UART0 也可选为 TEL2（102），选中时 rcS 在启动末尾启动实例并 `exit` 结束 NSH 控制台会话，让出串口；`SYS_AUTOCONFIG` 已导出并执行上游的参数复位语义；EKF 预测频率默认 50 Hz；本版启用双核 SMP（两核各约 85% 负载，EKF/控制器为主，`cpuload` 主题在本端口只作相对参考）。MPU-60X0 类 IMU 开机自动启动（500 Hz ODR / 250 Hz 读取、FIFO 溢出 0），8 路有刷电机输出以 LEDC 占空比在 GPIO1/3/4/5/6/7/8/9 运行（`PWM_MAIN_TIM0/TIM1` >400 Hz 为占空比、≤400 Hz 为 1–2 ms 电调脉冲），机架可选 4001/6001/8001/11001/12001/4099。WiFi 目标仍在移植中（旧的 100% CPU 空转根因已修复，初始化/扫描正常，STA 关联仍无事件），**不在本包内**。PSRAM 硬件可用但本镜像未启用。另有 `gcs`（地面站链路）目标源码一并收录（2026-11-27 验收，本包不附其镜像）。未解锁、未试飞。  
**Status: `openbl_esp32s3_sensors` was built, flashed to this N16R8 bench board and measured (2026-11-29 revision).** 16 MB partition layout with a runtime-QIO bootloader; parameters live in LittleFS on the `params` partition (0x410000, 256 KB) as one BSON file, with save/reset/read-back and survival across an application re-flash verified; UART2 is added as PX4 port TEL1 (`/dev/ttyS2`, TX=GPIO2 / RX=GPIO12, 115200 8N1) and rcS starts MAVLink instances from `MAV_0/1/2_CONFIG` (default `MAV_0_CONFIG=101` runs TEL1 from boot; the USB CDC instance is separate and always runs); UART0 can optionally serve as TEL2 (102) by handing the port over from the NSH console; `SYS_AUTOCONFIG` is exported and implements the upstream reset semantics; the EKF prediction rate defaults to 50 Hz; this revision enables dual-core SMP (both cores about 85 % busy, EKF/controllers dominate; the cpuload topic is only relative on this port). The MPU-60X0-class IMU starts automatically (500 Hz ODR / 250 Hz reads, zero FIFO overflows); eight brushed outputs run as LEDC duty on GPIO1/3/4/5/6/7/8/9 (`PWM_MAIN_TIM0/TIM1` >400 Hz = duty, ≤400 Hz = 1–2 ms ESC pulses); airframes 4001/6001/8001/11001/12001/4099. The WiFi target is still being ported (the 100 % CPU freeze root cause is fixed and init/scan work; STA association still produces no events) and is **not part of this package**. PSRAM works but is disabled. The `gcs` target sources are included (verified 2026-11-27; its image is not part of this package). Not armed, **not flown**.

## 依赖：先 diag1，再本包 / Dependency: diag1 first, then this package

本包不是独立导出，而是 [diag1](../diag1/) 之上的增量：同一固定 fork `v1.16.0-rc1`（`090e22da`），NuttX `75819a38`、apps `8ff533be`、Espressif HAL `65d20bfe`。先按 diag1 的 `apply_overlay.py` 得到 diag1 树，再应用本包。  
This is an increment on top of [diag1](../diag1/), not a standalone export: same pinned fork `v1.16.0-rc1` (`090e22da`), NuttX `75819a38`, apps `8ff533be`, Espressif HAL `65d20bfe`. Apply diag1 first, then this package.

```sh
python3 /path/to/PX4/diag1/apply_overlay.py   /path/to/private/PX4-Autopilot
python3 /path/to/PX4/sensors/apply_overlay.py /path/to/private/PX4-Autopilot
```

`apply_overlay.py` 先校验版本固定、非 Git 树、diag1 已应用，再安装 `overlay/` 下的最终文件：新文件排他创建，已存在且内容不同的文件先备份为 `<文件名>.pre-sensors`（排他创建，备份已存在则拒绝继续），安装后逐项比对 [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS)。支持 `--dry-run`。它不下载、不编译、不碰串口、不写飞控。  
`apply_overlay.py` checks the pins, that the tree is not a Git checkout, and that diag1 is applied, then installs the final files from `overlay/`: new files are created exclusively; existing files with different content are backed up as `<name>.pre-sensors` (exclusive create, refuses when a backup already exists) and then replaced. After installing it verifies every overlay file against [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS). `--dry-run` prints the plan. It never downloads, builds, opens a serial port or touches a flight controller.

## 本包改了什么 / What this package changes

| 项目<br>Item | 内容<br>Content |
|---|---|
| 新目标<br>New targets | `boards/openbl/esp32s3/sensors.px4board`、`gcs.px4board`；各自 `nuttx-config/{sensors,gcs}/defconfig`；[sensors ROMFS](../sensors/overlay/ROMFS/openbl_esp32s3_sensors/)（rcS、`rc.mc_*`、`rc.vehicle_setup`、六个机架脚本）与 [gcs ROMFS](../sensors/overlay/ROMFS/openbl_esp32s3_gcs/) 各一份 `rcS`。<br>`sensors.px4board` and `gcs.px4board`, their `nuttx-config/{sensors,gcs}/defconfig`, and one `rcS` per ROMFS root plus the airframe/multicopter scripts. |
| 16 MB 布局<br>16 MB layout | `nuttx-config/sensors/defconfig` 选 **N16R8**（16 MB flash，`CONFIG_ESP32S3_SPIRAM` 关闭）；`platforms/nuttx/CMakeLists.txt` 的 ESP 镜像参数为 `--flash_size 16MB`。固件包同时携带 16 MB QIO 引导、16 MB 分区表与 [引导工程](bootloader-16mb/README.md)。<br>The sensors defconfig selects **N16R8** (16 MB flash, `CONFIG_ESP32S3_SPIRAM` off); the ESP image args are `--flash_size 16MB`. The package also ships the 16 MB QIO bootloader, the 16 MB partition table and the [bootloader project](bootloader-16mb/README.md). |
| 参数持久化<br>Parameter store | 板级 `src/init.c`：`esp32s3_spiflash_init()` → `esp32s3_spiflash_alloc_mtdpart(0x410000, 0x40000, false)` → `register_mtddriver("/dev/mtdparams")` → `mkdir`/`nx_mount("littlefs")`（失败时 `forceformat` 兜底）；`param_set_default_file("/mnt/params/params.txt")` 在 `px4_platform_init()` **之前**，之后显式 `param_load_default()` 与 `param_control_autosave(true)`。defconfig 打开 `CONFIG_ESP32S3_SPIFLASH`、`CONFIG_ESP32S3_MTD`、`CONFIG_FS_LITTLEFS`；`board.h` 放行 SPIFLASH/MTD。整张表是一个 BSON 文件。<br>Board `src/init.c` sets up the LittleFS store on the `params` partition and registers `/dev/mtdparams`; `param_set_default_file` runs before `px4_platform_init()`, then `param_load_default()` and autosave are enabled. The defconfig enables SPIFLASH/MTD/LITTLEFS and `board.h` allows them. The whole table is one BSON file. |
| UART2 / TEL1<br>UART2 / TEL1 | defconfig `CONFIG_ESP32S3_UART2=y`、`TXPIN=2`、`RXPIN=12`、115200 8N1、无流控；`board.h` 加编译期引脚/波特率检查；`CONFIG_BOARD_SERIAL_TEL1="/dev/ttyS2"` 使参数生成器产生 `SER_TEL1_BAUD` 并把 TELEM 1（101）加入 `MAV_x_CONFIG` 选项（另有 GPS 1 = 201）。<br>defconfig enables UART2 (TX=GPIO2, RX=GPIO12, 115200 8N1, no flow control) with a compile-time pin check in `board.h`; `CONFIG_BOARD_SERIAL_TEL1="/dev/ttyS2"` generates `SER_TEL1_BAUD` and adds TELEM 1 (101) to the `MAV_x_CONFIG` choices (GPS 1 = 201). |
| UART0 / TEL2<br>UART0 / TEL2 | `CONFIG_BOARD_SERIAL_TEL2="/dev/ttyS0"`：`MAV_x_CONFIG` 增加 102（“TELEM 2”），生成 `SER_TEL2_BAUD`（rcS 默认 115200）。UART0 平时是 NSH 控制台；选中 102 时 rcS 在启动脚本末尾先起实例再 `exit` 结束控制台任务（nshlib 的 `exit` 即终止），串口交给 MAVLink；不选时控制台不变。<br>`CONFIG_BOARD_SERIAL_TEL2="/dev/ttyS0"`: adds 102 ("TELEM 2") to `MAV_x_CONFIG` and generates `SER_TEL2_BAUD` (rcS defaults it to 115200). UART0 normally runs the NSH console; with 102 selected rcS starts the instance at the end of the script and `exit`s, ending the console task; otherwise the console is untouched. |
| MAV 串口表<br>MAV serial table | 本目标不生成 PX4 的 `rc.serial`；rcS 按 `MAV_n_CONFIG` 显式启动：101 → `/dev/ttyS2` + `SER_TEL1_BAUD`，102 → `/dev/ttyS0` + `SER_TEL2_BAUD`（脚本末尾，随后 `exit`），201 → `/dev/ttyS1` + `SER_GPS1_BAUD`，并传 `MAV_n_MODE`/`MAV_n_RATE`；USB CDC 实例不在表内、始终启动。`param set-default SER_TEL1_BAUD 115200`。<br>This target does not generate `rc.serial`; rcS starts instances from `MAV_n_CONFIG` (101 → TEL1, 102 → UART0 at the end of the script followed by `exit`, 201 → GPS) with `MAV_n_MODE`/`MAV_n_RATE`; the USB CDC instance is separate and always starts. |
| 双核 SMP<br>Dual-core SMP | defconfig `CONFIG_SMP=y`、`CONFIG_SMP_NCPUS=2`。`print_load.cpp` 处理 `TSTATE_TASK_ASSIGNED`；`cpuload.cpp` 把每个 idle（pid < NCPUS）的运行时间折叠进 slot 0（`g_idle_start[NCPUS]`）并补 6 个 SMP note 钩子；`LoadMon.cpp` 用 `hrt_absolute_time()` 并按 NCPUS 归一；print_load 百分比归一；`openbl_diag cpu` 打印每核 idle 累计/切换次数。**`cpuload` 主题的绝对值不可信，真实负载看 `top`/`openbl_diag cpu`。**<br>`CONFIG_SMP=y`, `CONFIG_SMP_NCPUS=2` with the PX4 adaptations above; `openbl_diag cpu` dumps per-CPU idle counters. **The cpuload topic is relative only; use `top`/`openbl_diag cpu`.** |
| 修复：缺参告警<br>Fix: missing parameter | `SYS_AUTOCONFIG` 在 rcS 中用 `param greater` 读取，于是被标记“已使用”并导出给地面站（告警消失），同时执行上游的 `param reset_all` 排除列表。<br>`SYS_AUTOCONFIG` is read with `param greater` in rcS, marking it used and exporting it to the GCS while implementing the upstream `param reset_all` exclusion list. |
| 修复：RT timer<br>Fix: RT timer | **WiFi/PHY 一碰就 100% CPU 卡死**的根因：板级 init 从未调用 `esp32s3_rt_timer_init()`，systimer unit1/esp_timer 未初始化，`esp_timer_start_periodic` → `rt_timer_getcounter()` 在关中断的自旋锁里死等 `SYSTIMER_UNIT1_VALUE_VALID`。修法：`board_app_initialize` 在 `CONFIG_ESP32S3_RT_TIMER` 下调用一次 `esp32s3_rt_timer_init()`，并给 getcounter 的等待加超时。sensors 目标未启用 RT timer，不受影响；WiFi 目标修复后初始化/扫描正常。<br>**Root cause of the 100 % CPU freeze**: board init never called `esp32s3_rt_timer_init()`, so systimer unit 1 / esp_timer was uninitialised and `esp_timer_start_periodic` waited forever in `rt_timer_getcounter()` inside a spinlock with interrupts disabled. Fixed by calling the init once from `board_app_initialize` and bounding the snapshot wait. |
| 修复：CPU<br>Fix: CPU | `param set-default EKF2_PREDICT_US 20000`（50 Hz）；45 秒实测 `cpuload.load ≈ 0.25`。<br>50 Hz EKF default; `cpuload.load ≈ 0.25` measured at 45 s. |
| 双模式 PWM 与机架<br>Dual PWM mode and airframes | `pwm_servo.c`：`PWM_MAIN_TIM0/TIM1` ≤400 Hz → 1–2 ms 脉冲，>400 Hz → 0–100% 占空比；`airframes/4099_custom` 模板与 rcS 分支；`SYS_AUTOSTART` 4001/6001/8001/11001/12001/4099。<br>`pwm_servo.c` switches between 1–2 ms pulses (≤400 Hz) and 0–100 % duty (>400 Hz); new 4099_custom airframe; airframes 4001/6001/8001/11001/12001/4099. |
| 内存诊断<br>Memory diagnostics | `overlay/boards/openbl/esp32s3/src/openbl_diag.c` 增加 `openbl_diag heap` 与 `openbl_diag storage`（spiflash/mtd/mount 返回码，正常 0/0/0）。<br>`openbl_diag heap` and `openbl_diag storage` (spiflash/mtd/mount return codes; 0/0/0 is healthy). |
| 构建放行<br>Build wiring | 根 `CMakeLists.txt`、`src/lib/version/CMakeLists.txt`、`cmake/px4_git.cmake`、`platforms/nuttx/{CMakeLists.txt,cmake/init.cmake}`、`ROMFS/CMakeLists.txt` 的配置名判断现为 `diag\|gcs\|sensors\|wifi`（`wifi` 目标仍在移植，其板级文件不在本包内）。<br>The config-name checks in the six build files now read `diag\|gcs\|sensors\|wifi` (the wifi target is still being ported; its board files are not part of this package). |
| 板级守卫<br>Board guard | `include/board.h` 允许 `CONFIG_I2C_RESET`、SPIFLASH/MTD/UART2；`CONFIG_I2C_DRIVER` 仍禁止；UART2 引脚/波特率不符时编译失败。<br>`board.h` allows I2C_RESET, SPIFLASH/MTD and UART2; I2C_DRIVER stays forbidden; a wrong UART2 pin/baud fails the build. |
| IMU 驱动<br>IMU driver | `mpu9250_i2c` 兼容 MPU-60X0 类（`WHO_AM_I` 0x68，复位值 0x40，无 `ACCEL_CONFIG2`，340 LSB/°C）；无 SPI 框架时可编译；0x68 时 500 Hz ODR、2000 µs 采样间隔。<br>`mpu9250_i2c` accepts MPU-60X0-class parts and runs 0x68 parts at 500 Hz ODR with a 2000 µs sample period. |
| 链接依赖<br>Link deps | `mpu9250`、`bmp280`、`spl06` 的 CMake 增加 `drivers__device`，最小目标里没有别的模块带入 `device::I2C`。<br>`mpu9250`, `bmp280` and `spl06` now depend on `drivers__device`. |
| 保留的修复<br>Kept fixes | 开机 6–7 秒 `load_mon` 空 TCB 死机（`cpuload.cpp`/`LoadMon.cpp` 防御）；rcS 末尾 `mavlink boot_complete`（参数协议开机即用）；`esp32s3_usbserial.c` 64 字节批量发送、`txkick`、10 ms 兜底轮询、1024/512 B 软环。<br>The `load_mon` NULL-TCB crash guard, `mavlink boot_complete` at the end of rcS and the USB CDC batching fixes. |

早期变换以精确原文为锚点的脚本记录在 [patches/](patches/README.md)（构建树不是 Git 仓库，没有 `git diff`）；表中所有代码/脚本改动直接以最终文件收录在 `overlay/` 中，由 [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS) 逐项校验。  
Earlier transformations are recorded as exact-anchor scripts in [patches/](patches/README.md) (the build tree is not a Git repository, so there is no `git diff`); every code/script change is carried as a final file in `overlay/`, verified item by item against [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS).

`platforms/nuttx/CMakeLists.txt` 里的 ESP 镜像参数对 `diag|gcs|sensors` 三个目标统一为 `--flash_size 16MB`；本包只重编并实板验收 `sensors`。`gcs` 的最后一次实板验收是 2026-11-27 的 4 MB 布局，`nuttx-config/gcs/defconfig` 仍是那时的 N4 芯片选择（打包时统一为 LF 行尾，内容不变）；本轮没有重编 gcs，它的镜像不在本包内。  
The ESP image arguments apply `--flash_size 16MB` to diag, gcs and sensors alike; only `sensors` was rebuilt and verified on hardware in this package. `gcs` was last verified on 2026-11-27 against the 4 MB layout and keeps its N4 chip selection (`nuttx-config/gcs/defconfig`, normalized to LF when packaged, content unchanged); it was not rebuilt in this round, so its image is not part of this package.

## sensors 目标内容 / What the sensors target contains

| 功能<br>Feature | 配置<br>Configuration |
|---|---|
| 控制台与链路<br>Console and links | NSH 控制台在 UART0 `/dev/ttyS0`（TX43/RX44，115200 8N1）；原生 USB CDC `/dev/ttyACM0` 跑 MAVLink；TEL1 在 `/dev/ttyS2`（UART2，GPIO2/GPIO12）；GPS 在 `/dev/ttyS1`（UART1，GPIO17/GPIO18）。USB 侧 NSH 通过 MAVLink shell（`SERIAL_CONTROL`）进入。<br>NSH console on UART0; MAVLink on the native USB CDC; TEL1 on `/dev/ttyS2` (UART2); GPS on `/dev/ttyS1` (UART1). Reach NSH over USB through the MAVLink shell. |
| IMU<br>IMU | `mpu9250_i2c` 接 PX4 逻辑总线 1（NuttX 控制器 0），I²C0 SDA11/SCL10，地址 0x68；驱动按 `WHO_AM_I` 识别，0x68 走 500 Hz 通路。<br>`mpu9250_i2c` on PX4 logical bus 1 (NuttX controller 0), I²C0 SDA11/SCL10, address 0x68. |
| 气压计<br>Barometer | `bmp280` 与 `spl06` 均已编入，`rcS` 对 0x76/0x77 各试一次；无气压计时干净失败。BMP280：寄存器 0xD0 = 0x58；SPL06：寄存器 0x0D = 0x10。<br>`bmp280` and `spl06` are compiled in and probed at 0x76/0x77; they fail cleanly without a chip. BMP280: 0xD0 = 0x58; SPL06: 0x0D = 0x10. |
| 模块<br>Modules | sensors、land_detector、commander、EKF2、MAVLink、dataman、events、navigator、`rc_update`、`manual_control`、`pwm_out`、`control_allocator`、多旋翼控制器、`flight_mode_manager`、`load_mon`。<br>sensors, land_detector, commander, EKF2, MAVLink, dataman, events, navigator, rc_update, manual_control, pwm_out, control_allocator, the multicopter controllers, flight_mode_manager and load_mon. |
| 输出与存储<br>Outputs and storage | 8 路有刷/无刷输出：GPIO1/3/4/5/6/7/8/9（`pwm_out` + `PWM_MAIN` 混控，1000 µs = 0 %，2000 µs = 100 %；频率由 `PWM_MAIN_TIM0/TIM1` 选模式）。机架由 `SYS_AUTOSTART` 选择并可持久化；参数存 flash（见上）。**无解锁路径**。<br>Eight outputs on GPIO1/3/4/5/6/7/8/9 (`pwm_out` + `PWM_MAIN`; 1000 µs = 0 %, 2000 µs = 100 %; mode from `PWM_MAIN_TIM0/TIM1`). Airframe from `SYS_AUTOSTART` (persistent); parameters in flash. **No arming path.** |
| Flash 与内存<br>Flash and RAM | 16 MB flash、`factory` 4 MB、`params` 256 KB（LittleFS 参数文件）；镜像头 DIO / 40 MHz / 16 MB，运行期 flash 由 16 MB QIO 引导设为 80 MHz QIO。8 MB PSRAM 物理可用，但 `CONFIG_ESP32S3_SPIRAM` 关闭。<br>16 MB flash, `factory` 4 MB, `params` 256 KB (LittleFS); app header DIO / 40 MHz / 16 MB, runtime QIO 80 MHz from the bootloader. PSRAM is usable but disabled. |

## 启动脚本与顺序 / Startup script and order

[rcS](overlay/ROMFS/openbl_esp32s3_sensors/init.d/rcS) 的命令序列：`set +e` → 横幅 → `dataman start -r` → `SYS_AUTOCONFIG` 复位判断（`param reset_all ...`）→ `sleep 5` → 向 `/dev/ttyACM0` 写一行启动文本 → `param set-default SER_TEL1_BAUD 115200` → 按 `MAV_0/1/2_CONFIG` 启动串口 MAVLink 实例 → `mavlink start -d /dev/ttyACM0` → `param set IMU_GYRO_RATEMAX 250`、`param set-default EKF2_PREDICT_US 20000` → `mpu9250_i2c -I -b 1 start` → `bmp280`/`spl06` 各两次探测 → `sensors start` → GPS（`GPS_1_CONFIG=201` 时）→ `ekf2 start` → `param set-default SYS_AUTOSTART 4001` 与对应 airframe 脚本、`PWM_MAIN_FUNC1..8` → `param set-default PWM_MAIN_TIM0/TIM1 16000` → `rc_update`/`manual_control`/`commander`/`pwm_out` → `rc.vehicle_setup` → `navigator start` → `load_mon start` → `mavlink boot_complete` → `param set-default SER_TEL2_BAUD 115200` 与三行 102 判断（选中则以 `/dev/ttyS0` 启动实例并 `exit` 结束控制台）。  
The [rcS](overlay/ROMFS/openbl_esp32s3_sensors/init.d/rcS) sequence is: `set +e`, banner, `dataman start -r`, the `SYS_AUTOCONFIG` reset check, `sleep 5`, one line to `/dev/ttyACM0`, `param set-default SER_TEL1_BAUD 115200`, the MAVLink serial instances from `MAV_0/1/2_CONFIG`, `mavlink start -d /dev/ttyACM0`, `IMU_GYRO_RATEMAX 250` and `EKF2_PREDICT_US 20000`, the IMU and barometer starts, `sensors start`, GPS (when `GPS_1_CONFIG=201`), `ekf2 start`, the airframe script and PWM bindings, `rc_update`/`manual_control`/`commander`/`pwm_out`, `rc.vehicle_setup`, `navigator`, `load_mon`, `mavlink boot_complete`, then the `SER_TEL2_BAUD` default and the three 102 checks (when selected: start on `/dev/ttyS0` and `exit`, ending the console).

- **`set +e` 是必需的：** NSH 默认在脚本遇到第一个非零退出命令时中止整个 rcS。`mavlink start` 只等 100 ms 实例注册，开机早期可能返回 1；无气压计时的探测也返回非零。  
  **`set +e` is required:** NSH aborts an rcS script at the first non-zero exit status; `mavlink start` can return 1 early in boot and the barometer probes fail without a chip.
- **顺序是实测出来的：** 驱动放在 `mavlink start` 之后（上游风格）时 IMU 每次开机都探测失败；现在模块先起、驱动后起、`ekf2` 最后起。  
  **The order was measured:** with drivers after `mavlink start`, the IMU probe failed on every boot; modules now start first, drivers next, `ekf2` last.
- **`mavlink boot_complete` 必须在最后：** `MavlinkReceiver` 只在 `Mavlink::boot_complete()` 置位后处理参数协议，否则要等 20 秒兜底。  
  **`mavlink boot_complete` must stay at the end:** parameter requests are only handled once boot_complete is set, otherwise the 20 s fallback applies.
- **USB CDC 实例在串口表之外：** 串口页的 `MAV_n_CONFIG` 只控制 TEL1/GPS；USB 实例始终启动，便于台架与地面站调试。  
  **The USB CDC instance is outside the serial table:** `MAV_n_CONFIG` only selects TEL1/GPS; the USB instance always starts for bench and GCS debugging.
- 打包时 ROMFS 剪裁器会剥离 rcS 中的注释行，镜像里的有效命令与交付包 `STARTUP.txt`（从板子读回）一致。  
  The ROMFS pruner strips comment lines; the effective commands match `STARTUP.txt` in the firmware package (read back from the board).

## 实板验收 / Hardware results

**2026-11-29（本版）**：`ver all` 内嵌身份为 `Build datetime: Nov 29 2026 04:53:26`、`Build variant: sensors`、`git-hash 090e22da…`、NuttX 12.10.0、GCC 13.2.0、MCU ESP32S3 rev. A。干净构建目录编译。

| 项目<br>Item | 实测值<br>Measured |
|---|---|
| 参数持久化<br>Parameters persist | `param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → 复位 → `2.7500`；随后整包应用重刷（分区表未动）仍为 `2.7500`。`openbl_diag storage` = `0/0/0`。<br>`param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → reset → `2.7500`; still `2.7500` after re-flashing the application. `openbl_diag storage` = `0/0/0`. |
| 设备节点<br>Device nodes | `ls /dev`：`ttyS0`、`ttyS1`、`ttyS2`、`ttyACM0`、`mtdparams`。<br>`ls /dev`: `ttyS0`, `ttyS1`, `ttyS2`, `ttyACM0`, `mtdparams`. |
| MAVLink 实例<br>MAVLink instances | `mavlink status`：instance #0 `serial (/dev/ttyS2 @115200)`，上限 1200 B/s（`MAV_0_RATE`）；instance #1 `USB CDC (/dev/ttyACM0 @2000000)`，上限 100000 B/s。前者来自默认 `MAV_0_CONFIG=101`，后者始终存在。<br>instance #0 on `/dev/ttyS2 @115200` (1200 B/s from `MAV_0_RATE`) via the default `MAV_0_CONFIG=101`; instance #1 USB CDC at 100000 B/s. |
| 串口参数<br>Serial parameters | `SER_TEL1_BAUD = 115200`（已使用）、`SER_GPS1_BAUD = 0`（Auto，已使用）、`MAV_0_CONFIG = 101`、`MAV_1_CONFIG = MAV_2_CONFIG = 0`（可选 101/201）。<br>`SER_TEL1_BAUD = 115200`, `SER_GPS1_BAUD = 0` (Auto), `MAV_0_CONFIG = 101`, `MAV_1/2_CONFIG = 0` (choices 101/201). |
| `SYS_AUTOCONFIG` | 出现在 `PARAM_VALUE` 导出列表（此前缺失导致地面站告警）；导出参数 812 条（含哈希项）。<br>Exported in `PARAM_VALUE` now (previously missing); 812 distinct names including the hash entry. |
| CPU | 45 秒时 `cpuload.load ≈ 0.25`、`ram_usage ≈ 0.53`（两个 MAVLink 实例）。<br>`cpuload.load ≈ 0.25`, `ram_usage ≈ 0.53` at 45 s with two MAVLink instances. |
| 传感器<br>Sensors | `listener sensor_accel` / `sensor_gyro` 正常（device_id 2385929，I²C0 0x68），`error_count 0`。<br>`sensor_accel` / `sensor_gyro` publishing (device_id 2385929, I²C0 0x68), `error_count 0`. |
| 双核 SMP<br>Dual-core SMP | `ps` 有 CPU0/CPU1 IDLE 且任务分两核；90 秒验收 91 心跳、804 参数、读写/shell 通过。`top`：单核 `wq:INS0` 35%、`wq:rate_ctrl` 13%；SMP `wq:INS0` 48%、`wq:nav_and_controllers` 34%、`wq:rate_ctrl` 27%；`ekf2 stop` 后 cpuload≈0.1；EKF 更新 3.7→4.4 ms。<br>`ps` shows both idle tasks; 90 s acceptance passes. `top`: single-core `wq:INS0` 35 %, `wq:rate_ctrl` 13 %; SMP `wq:INS0` 48 %, `wq:nav_and_controllers` 34 %, `wq:rate_ctrl` 27 %; `ekf2 stop` → cpuload ~0.1. |
| UART0/TEL2<br>UART0/TEL2 | `MAV_2_CONFIG=102` + 保存 + 重启：`mavlink status` 出现 instance #2 `serial (/dev/ttyS0 @115200)`（5760 B/s），`ps` 无 `nsh_main`，USB/TEL1 正常；改回 0 重启后 `nsh_main`（PID 2）恢复、ttyS0 实例消失。<br>`MAV_2_CONFIG=102` + save + reboot: instance #2 on `/dev/ttyS0 @115200` (5760 B/s), no `nsh_main` in `ps`, USB/TEL1 fine; back to 0 and reboot: `nsh_main` returns and the ttyS0 instance is gone. |
| 会话<br>Sessions | 每次打开 COM68 复位芯片（约 10.5 s 后首个心跳）；`ver all`、`mavlink status`、`param show`、`listener`、`cat /etc/init.d/rcS` 均可执行。<br>Every host session resets the chip (first heartbeat ~10.5 s); `ver all`, `mavlink status`, `param show`, `listener` and `cat /etc/init.d/rcS` all work. |

**2026-11-28（上一版，仍成立）**：122 秒会话 90 个心跳（间隔 0.78–1.83 s）、815 条 `PARAM_VALUE`、按名/按索引读参、`PARAM_SET` 两次应答并读回 2.2500、3 条 NSH 命令；`ekf2` 姿态 `attitude: 1`；`pwm_out` 8 通道 1000–2000 µs；`load_mon` 稳定；I²C 总线只有 0x68。`mpu9250_i2c status` 当时为 `Running on I2C Bus 1, Address 0x68`、FIFO 溢出 0。重刷复验 117.8 秒全通过。  
**2026-11-28 (previous revision, still valid):** 90 heartbeats in 122 s, 815 `PARAM_VALUE`, reads by name/index, `PARAM_SET` acknowledged twice with 2.2500 read-back, three NSH commands; EKF2 `attitude: 1`; `pwm_out` 8 channels; `load_mon` stable; only 0x68 on I²C. Re-flash acceptance passed in 117.8 s.

## 关键发现 / Findings

1. **10 万次/秒的总线上限：** 板载 I²C0 跑 100 kHz 正常，150 kHz 也可通信，200 kHz 不应答。MPU-9250 驱动假定 1 kHz × 12 字节 FIFO 流，100 kHz 总线排不空，512 字节 FIFO 持续溢出并每秒复位数次。按 0x68 降到 500 Hz（`SMPLRT_DIV=1`）、每 4 ms 读一次后溢出归零，EKF2 以更低频率消化 250 Hz 的 IMU。  
   **100 kHz bus ceiling:** I²C0 runs at 100 kHz, answers at 150 kHz, does not at 200 kHz. The 1 kHz MPU-9250 FIFO stream cannot be drained, so 0x68 parts run at 500 Hz with 4 ms reads and overflows went to zero.
2. **`mpu9250_i2c -I -b 1 status` 是假阴性：** 带参数的 status 按总线实例匹配地址会报未运行；用不带参数名的 `mpu9250_i2c status` 检查。  
   **`mpu9250_i2c -I -b 1 status` is a false negative:** use plain `mpu9250_i2c status`.
3. **RC 预检刷屏的根因是参数按模块裁剪：** 未设 `DISABLE_PARAMS_MODULE_SCOPING` 时参数只来自被编译模块；`rc_update` 未编入则 `RC1..18_*` 全缺，`rcCalibrationCheck` 每通道都失败。编入并启动 `rc_update` 后参数表 1171 条、刷屏消失。  
   **Module-scoped parameters:** parameters only exist for compiled modules; without `rc_update` every RC channel failed the calibration check. With it the table holds 1171 parameters and the spam is gone.
4. **无气压计时不要指望高度：** EKF2 只有姿态；装好气压计并重启后才会出现高度源。  
   **No altitude without a barometer:** EKF2 is attitude-only until a barometer is fitted.
5. **每次打开/关闭 USB CDC 会话都会复位板子：** 原生 USB-Serial/JTAG 的行为，不是看门狗；QGC 直连 COM 口同样会触发，台架请用 UDP 桥。  
   **Opening/closing the USB CDC resets the board:** native USB-Serial/JTAG behaviour, not a watchdog; use the UDP bridge for QGC on the bench.
6. **参数持久化靠板级文件后端，不是 STM32 的 flashfs：** PX4 在设置了参数文件路径时走“整表一个 BSON 文件”的路径；`param_init()` 不会自动加载文件，必须在 `px4_platform_init()` 之后显式 `param_load_default()`。改 1 个参数约 78 字节写 LittleFS。  
   **Persistence uses the file backend, not STM32 flashfs:** with a parameter file configured PX4 saves the whole table as one BSON file; `param_init()` does not load it, so `param_load_default()` must be called explicitly after `px4_platform_init()`. One changed parameter costs about 78 bytes.
7. **运行期 flash 模式看二级引导，不看应用镜像头：** 应用 `--flash_mode dio --flash_freq 40m` 与 NuttX `CONFIG_ESP32S3_FLASH_MODE_DIO` 都不改变运行期速度；IDF 5.3.1 引导要打开运行期 QIO（`CONFIG_FLASHMODE_QIO=y`，镜像头字符串仍为 `dio`），否则 EKF 约 5.2 ms。工程与复现步骤见 [bootloader-16mb](bootloader-16mb/README.md)。  
   **Runtime flash mode comes from the bootloader:** the app header does not change it; the IDF 5.3.1 bootloader must enable runtime QIO. See [bootloader-16mb](bootloader-16mb/README.md).
8. **PSRAM 可用，但放进系统堆会慢一倍：** 显式映射（`CONFIG_ESP32S3_SPIRAM_MAP=y`、窗口 `0x3c400000` + 8 MB）加一处 NuttX 补丁可映射并通过 memtest，但 EKF 5.2 ms 的性能结论不变；本镜像保持关闭。  
   **PSRAM in the system heap halves EKF throughput:** an explicit window plus a NuttX patch maps and passes memtest, but performance is unchanged; the image keeps PSRAM off.
9. **“已使用”参数才导出给地面站：** PX4 只导出启动期间被读取过的参数（`param show` 亦然），所以 rcS 里引用过的名字会自动出现在地面站参数列表里；不引用就“缺失”。  
   **Only used parameters are exported:** parameters read during boot (or by `param show`) are exported to a GCS; names never read appear as "missing".

10. **没有 GCS 心跳时只有最小消息集：** PX4 在链路未看到地面站心跳前只发 `HEARTBEAT`/`SYS_STATUS`/`SERVO_OUTPUT_RAW`/`EXTENDED_SYS_STATE`/`MISSION_CURRENT` 等（约 150 B/s）；以 1–2 Hz 发送 sysid 255、compid 190 的 `HEARTBEAT` 后 `ATTITUDE`（约 15–20 Hz）等全量流才出现。用自建脚本抓包或验收时要先发心跳，QGC 会自动发。  
   **Minimal message set until a GCS heartbeat:** until the link sees a ground-station heartbeat PX4 sends only `HEARTBEAT`, `SYS_STATUS`, `SERVO_OUTPUT_RAW`, `EXTENDED_SYS_STATE`, `MISSION_CURRENT` (~150 B/s); sending a `HEARTBEAT` (sysid 255, compid 190) at 1-2 Hz enables the full streams (`ATTITUDE` ~15-20 Hz etc.). Scripts and acceptance tests must send a heartbeat first; QGC does it automatically.

## 构建与刷写 / Build and flash

```sh
cmake -S /path/to/private/PX4-Autopilot -B /path/to/build-sensors -G Ninja -DCONFIG=openbl_esp32s3_sensors
cmake --build /path/to/build-sensors --target px4 --parallel 8
cmake --build /path/to/build-sensors --target openbl_sensors_bin
```

`gcs` 目标把 `openbl_esp32s3_sensors` 换成 `openbl_esp32s3_gcs`、输出目标换成 `openbl_gcs_bin`。构建主机需要 Xtensa ESP32-S3 GCC（本包镜像为 13.2.0）、PX4/NuttX 主机工具和 `esptool.py`。  
For `gcs`, substitute `openbl_esp32s3_gcs` and `openbl_gcs_bin`. The host needs the Xtensa ESP32-S3 GCC (13.2.0 for the shipped image), the PX4/NuttX host tools and `esptool.py`.

刷写布局见[固件包](../../../built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md)：应用写在 `0x10000`（`factory` 分区 `0x400000`），16 MB QIO 引导写 `0x0`、16 MB 分区表写 `0x8000`。只刷应用不会擦除 `params` 分区。用 USB-JTAG 刷完必须**断电重启**，否则芯片停在 ROM 下载模式。  
The flash layout is in the [firmware package](../../../built已编译固件/PX4/OpenblESP32S3-sensors-v1.16.0-rc1-090e22da/README.md): app at `0x10000`, bootloader at `0x0`, partition table at `0x8000`. Flashing the app alone does not erase the `params` partition. **Power-cycle after flashing over USB-JTAG.**

## 边界 / Limits

- 无解锁路径；8 路 PWM 已在台架启动，但未解锁、未接电机。接电机前断动力并用示波器确认。  
  No arming path; keep motor power disconnected and scope the pins before connecting a motor.
- 未做完整校准、未装气压计/罗盘、未试飞；`attitude: 1` 只说明 EKF2 有 IMU 输入。校准路径中暂时保留一行 `[caldbg]` STATUSTEXT。  
  No full calibration, no barometer/compass, not flown; a temporary `[caldbg]` STATUSTEXT remains in the calibration path.
- UART0 转给 MAVLink 后本地控制台消失：用 QGC 的 MAVLink Console，或经 USB/TEL1 把 `MAV_n_CONFIG` 改回并重启；全部链路不可用时需重刷应用或用 esptool 擦除参数分区（0x410000，256 KB）。UART0 为 3.3 V TTL（GPIO43 TX / GPIO44 RX）。  
  **UART0 handed to MAVLink:** the local console is gone; use QGC's MAVLink Console or set the row back over USB/TEL1 and reboot. If no link works, re-flash or erase the params partition (0x410000, 256 KB). UART0 is 3.3 V TTL (GPIO43 TX / GPIO44 RX).
- WiFi 目标不在本包内：旧的 100% CPU 卡死根因（板级 init 未调用 `esp32s3_rt_timer_init()`，systimer unit1/esp_timer 未初始化）已修复，WiFi 初始化/扫描/STA 启动正常；但 `esp_wifi_connect()` 返回 0 后仍没有任何 STA 连接/断开事件，关联不成立（配置回读、信道、BSSID、STA-only、WPA3 关闭均已排除）。工作暂停，下一步对齐 HAL 版本或外挂 WiFi 模块。  
  The WiFi target is not in this package: the 100 % CPU freeze root cause (uninitialised RT timer/esp_timer) is fixed and init/scan work, but STA association still produces no events. Work is paused; next: align the HAL or use an external module.
- 镜像 `Build datetime: Nov 29 2026 04:53:26` 来自本版干净构建目录，与交付镜像一一对应。  
  The embedded build datetime comes from this revision's clean build directory and matches the shipped image.
