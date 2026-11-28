# OpenblESP32S3 · PX4 sensors v1.16.0-rc1（090e22da）· N16R8 16 MB

**本版把台架验证过的三项能力加进镜像：① 参数真正落盘——16 MB 分区表的 `params` 分区（0x410000，256 KB）挂 LittleFS，PX4 把整张参数表存成一个文件，改参数、选机架、校准结果都能跨重启保留；② 新增第三路 UART（UART2）并作为 PX4 串口 TEL1（`/dev/ttyS2`，TX=GPIO2 / RX=GPIO12，115200 8N1），rcS 按 `MAV_0/1/2_CONFIG` 起 MAVLink 实例，地面站“串口”页现在能真正配置实例和波特率（含 GPS 口 `SER_GPS1_BAUD`）；③ 把 EKF 预测频率降到 50 Hz 作为默认值，CPU 从约 100% 降到约 25%。另外补齐了 `SYS_AUTOCONFIG`（地面站缺参告警消失，同一参数现在真的执行参数复位）。实板实测：参数保存→复位→读回、应用重刷后参数仍在、`/dev/ttyS2` 上 MAVLink 实例运行、`SYS_AUTOCONFIG` 已导出。未解锁、未试飞。**
**This revision adds three bench-verified capabilities. (1) Parameters really persist: LittleFS is mounted on the `params` partition (0x410000, 256 KB) of the 16 MB table and PX4 stores the whole parameter set as a single file, so parameter changes, airframe selection and calibration results survive a reboot. (2) A third UART (UART2) is added as PX4 port TEL1 (`/dev/ttyS2`, TX=GPIO2 / RX=GPIO12, 115200 8N1); rcS starts MAVLink instances from `MAV_0/1/2_CONFIG`, so the ground station's Serial page now actually configures instances and baud rates (including the GPS port via `SER_GPS1_BAUD`). (3) The EKF prediction rate defaults to 50 Hz, cutting CPU load from about 100 % to about 25 %. `SYS_AUTOCONFIG` is now read at boot: the ground-station "missing parameter" warning is gone and the parameter performs the real parameter reset. Measured on the board: save → reset → read-back, parameters still present after re-flashing the application, a MAVLink instance running on `/dev/ttyS2`, and `SYS_AUTOCONFIG` exported. Not armed, not flown.**

| 文件<br>File | 说明<br>Description |
|---|---|
| `openbl_esp32s3_sensors.bin` | ESP32-S3 应用，1,257,248 字节，写入 `0x10000`；镜像头 DIO / 40 MHz / 16 MB，5 段，入口 `0x40378c7c`。SHA-256 `2be54a923ccdab8f2db18bfdabdefac3996a7875af28bd62ed071d8588074f84`。<br>ESP32-S3 application, 1,257,248 bytes, write to `0x10000`; header DIO / 40 MHz / 16 MB, 5 segments, entry `0x40378c7c`. SHA-256 `2be54a92…4f84`. |
| `openbl_esp32s3_sensors.elf` | 对应 ELF，26,222,008 字节。SHA-256 `29fbf4b5f2a52973acb53c57866bef15f8cbab8d35c4feee2d773d53ba8af4c3`。<br>Matching ELF, 26,222,008 bytes. SHA-256 `29fbf4b5…f4c3`. |
| `bootloader-16m-qio.bin` | 二级引导，写 `0x0`（22,544 B）；镜像头 DIO / 80 MHz / 16 MB，运行期 QIO 80 MHz。SHA-256 `434a975a2b70250758c3f69f2a71485c905e8e9c733df5bbd2c1906ef1d97f20`。本版未改动。<br>Second-stage bootloader at `0x0` (22,544 B); header DIO / 80 MHz / 16 MB, runtime QIO at 80 MHz. SHA-256 `434a975a…7f20`. Unchanged in this revision. |
| `partition-table-16m.bin` | 16 MB 分区表，写 `0x8000`（3,072 B）：`factory` 从 `0x10000` 起、容量 `0x400000`，`params 0x410000/256K`（本版起由 PX4 参数文件使用）、`storage 0x450000/0xBB0000`（未使用）。SHA-256 `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691`。本版未改动。<br>16 MB partition table at `0x8000` (3,072 B): `factory` from `0x10000`, size `0x400000`, `params 0x410000/256K` (used by the PX4 parameter file since this revision) and `storage 0x450000/0xBB0000` (unused). SHA-256 `38e169fd…5691`. Unchanged. |
| `partitions-16m.csv` | 分区表源文件；用 IDF `gen_esp32part.py --flash-size 16MB` 重新生成与上表逐字节一致。<br>Partition-table source; regenerating it with IDF `gen_esp32part.py --flash-size 16MB` reproduces the binary byte for byte. |
| `flash-layout.json` | 地址与分区清单。<br>Flash layout manifest. |
| `build-verification.json` | 镜像头、分段、校验和、20 个 ELF 函数逐字节哈希、引导/分区表事实、内嵌身份、本版改动清单与 2026-11-29 实板记录。<br>Image header, segments, checksums, byte-level hashes of 20 ELF functions, bootloader/partition facts, embedded identity, the change list and the 2026-11-29 bench records. |
| `source-revisions.json` | 源码固定与不可获取的可选 gitlink 记录。<br>Source pins and the optional gitlinks that were not materialised. |
| `STARTUP.txt` | 本版从运行中的板子经 MAVLink shell 读回 `/etc/init.d/rcS` 的有效内容（注释行已在 ROMFS 中剥离），包含 UART2/TEL1、MAV_0/1/2 串口表、EKF 50 Hz 默认值与 `SYS_AUTOCONFIG` 处理。<br>The effective `/etc/init.d/rcS` read back from the running board over the MAVLink shell (comment lines are stripped in ROMFS), including the UART2/TEL1 and MAV_0/1/2 serial table, the 50 Hz EKF default and the `SYS_AUTOCONFIG` handling. |
| `SHA256SUMS` | 除 README 外全部文件的 SHA-256。<br>SHA-256 of every file except this README. |

源码、构建方式、引导工程与全部实测发现见[源码包](../../../src编译源代码资料/PX4/sensors/README.md)，16 MB 引导的工程与构建步骤见[引导说明](../../../src编译源代码资料/PX4/sensors/bootloader-16mb/README.md)。  
Sources, build steps, the bootloader project and the full set of measured findings are in the [source package](../../../src编译源代码资料/PX4/sensors/README.md); the 16 MB bootloader project is described in [bootloader-16mb](../../../src编译源代码资料/PX4/sensors/bootloader-16mb/README.md).

## 本版改了什么 / What changed in this revision

按“新增 / 修复 / 构建改动 / 默认值”分开列出；上一版的修复（启动 6–7 秒死机、参数协议 20 秒不可用、USB CDC 逐字节发包）在本版全部保留。  
Separated into features, fixes, build changes and defaults. The previous revision's fixes (the 6–7 s boot crash, the 20 s parameter-protocol dead window, one-USB-packet-per-byte CDC transmit) are all carried over.

| 类别<br>Class | 内容<br>Content |
|---|---|
| 新增<br>Feature | **参数持久化（实板验证）**：`esp32s3_spiflash_init()` → `esp32s3_spiflash_alloc_mtdpart(0x410000, 0x40000)` → `register_mtddriver("/dev/mtdparams")` → LittleFS 挂到 `/mnt/params`；`param_set_default_file("/mnt/params/params.txt")` 在 `px4_platform_init()` 之前设置，之后显式 `param_load_default()` 再 `param_control_autosave(true)`。整张表是**一个** BSON 文件（改 1 个参数约 78 字节），不是逐参数分散存储。实测 `param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → 复位 → `2.7500`；随后整包应用重刷（分区表未动）参数仍在。NuttX 配置相应打开 `CONFIG_ESP32S3_SPIFLASH/MTD` 与 `CONFIG_FS_LITTLEFS`。<br>**Parameter persistence (verified on hardware)**: as above; the whole table is **one** BSON file (~78 bytes per changed parameter), not split per parameter. Measured `param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → reset → `2.7500`, and the value survived re-flashing the whole application (partition table untouched). NuttX options `CONFIG_ESP32S3_SPIFLASH/MTD` and `CONFIG_FS_LITTLEFS` are enabled. |
| 新增<br>Feature | **UART2 / TEL1**：NuttX `CONFIG_ESP32S3_UART2`，TX=GPIO2、RX=GPIO12、115200 8N1、无流控（`board.h` 里有编译期引脚检查）；`CONFIG_BOARD_SERIAL_TEL1="/dev/ttyS2"` 使 PX4 生成 `SER_TEL1_BAUD`（默认 57600，rcS 用 `param set-default` 设为 **115200**）并把 “TELEM 1” 加入 `MAV_x_CONFIG` 的可选值（101 = TEL1，201 = GPS 1）。<br>**UART2 / TEL1**: NuttX `CONFIG_ESP32S3_UART2` with TX=GPIO2, RX=GPIO12, 115200 8N1, no flow control (compile-time pin check in `board.h`); `CONFIG_BOARD_SERIAL_TEL1="/dev/ttyS2"` makes PX4 generate `SER_TEL1_BAUD` (default 57600, set to **115200** with `param set-default` in rcS) and adds "TELEM 1" to the `MAV_x_CONFIG` choices (101 = TEL1, 201 = GPS 1). |
| 新增<br>Feature | **MAV_0/1/2 串口实例表**：本目标不生成 PX4 的 `rc.serial`，rcS 里按 `MAV_n_CONFIG` 显式起实例——`mavlink start -d /dev/ttyS2 -b p:SER_TEL1_BAUD -m p:MAV_n_MODE -r p:MAV_n_RATE -x`（201 则换到 `/dev/ttyS1` + `SER_GPS1_BAUD`）。默认 `MAV_0_CONFIG=101`，所以上电后 TEL1 上就有一个 MAVLink 实例；USB CDC 实例不在表里、始终启动。地面站“串口”页改端口/波特率后重启即生效；GPS 驱动仍由 `GPS_1_CONFIG=201` + `SER_GPS1_BAUD` 打开。<br>**MAV_0/1/2 serial table**: this target does not generate PX4's `rc.serial`, so rcS starts instances explicitly from `MAV_n_CONFIG` (TEL1 `/dev/ttyS2` + `SER_TEL1_BAUD`, or GPS `/dev/ttyS1` + `SER_GPS1_BAUD` for 201), passing `MAV_n_MODE`/`MAV_n_RATE`. The default is `MAV_0_CONFIG=101`, so a MAVLink instance runs on TEL1 after boot; the USB CDC instance is not part of the table and always runs. Changes made on the ground station's Serial page apply after a reboot. The GPS driver still uses `GPS_1_CONFIG=201` and `SER_GPS1_BAUD`. |
| 修复<br>Fix | **地面站报“固件缺少参数 SYS_AUTOCONFIG”**：PX4 只向地面站导出“已使用”参数，`SYS_AUTOCONFIG` 从未被读取，所以不在导出表里。rcS 现在用 `param greater SYS_AUTOCONFIG 0` 读取它——告警消失，同时补齐了上游语义：置 1 时执行 `param reset_all SYS_AUTOSTART SYS_PARAM_VER RC* CAL_* COM_FLTMODE* LND_FLIGHT* TC_* COM_FLIGHT*`（保留机架、参数版本、RC/传感器校准、飞行模式与飞行计数）。<br>**GCS "firmware is missing parameter SYS_AUTOCONFIG"**: PX4 exports only *used* parameters to a GCS and `SYS_AUTOCONFIG` was never read. rcS now reads it with `param greater SYS_AUTOCONFIG 0` — the warning is gone and the upstream semantics are implemented: when set to 1 it runs `param reset_all` with the upstream exclusion list. |
| 修复<br>Fix | **CPU 长期接近 100%**：默认 `EKF2_PREDICT_US=4000`（250 Hz）在单核 ESP32-S3 上把 CPU 打满。rcS 设默认值 **20000（50 Hz）**；实测 45 秒时 `cpuload.load ≈ 0.25`（此时已有 TEL1 + USB 两个 MAVLink 实例）。姿态角速率环不受影响。<br>**CPU near 100 %**: the default 250 Hz EKF saturated the single core. rcS now defaults `EKF2_PREDICT_US` to **20000 (50 Hz)**; measured `cpuload.load ≈ 0.25` at 45 s with both the TEL1 and USB MAVLink instances running. The attitude rate loop is unaffected. |
| 新增<br>Feature | **有刷/无刷输出双模式与自定义机架**（上一轮完成、本版首次随包）：`PWM_MAIN_TIM0/TIM1` ≤400 Hz 时输出 1–2 ms 电调脉冲，>400 Hz（默认 16000）时输出 0–100% 占空比；8 路为 GPIO1/3/4/5/6/7/8/9。新增 `airframes/4099_custom` 模板与 rcS 分支。运行期改频率需冷启动。<br>**Brushed/brushless dual output mode and custom airframe** (done in the previous round, first shipped here): `PWM_MAIN_TIM0/TIM1` ≤400 Hz yields 1–2 ms ESC pulses, >400 Hz (default 16000) yields 0–100 % duty; 8 outputs on GPIO1/3/4/5/6/7/8/9. New `airframes/4099_custom` template and rcS branch. Changing the rate at runtime needs a cold boot. |
| 保留<br>Kept | 上一版的三项修复：`load_mon` 空 TCB 死机（`cpuload.cpp`/`LoadMon.cpp` 防御）、rcS 末尾 `mavlink boot_complete`、USB CDC 64 字节批量发送与 1024/512 字节软环。<br>The previous revision's three fixes: the `load_mon` NULL-TCB crash, `mavlink boot_complete` at the end of rcS, and the USB CDC 64-byte batching with 1024/512-byte rings. |
| 构建改动<br>Build change | rcS、NuttX UART2 配置、`board.h`、`sensors.px4board`、板级 `init.c`（flash 存储初始化）、`pwm_servo.c`、机架脚本与 `accelerometer_calibration.cpp`（暂时保留一行 `[caldbg]` 校准诊断 STATUSTEXT，便于下一次校准排查）。本版在干净构建目录中编译（`Build datetime: Nov 29 2026 04:53:26`）。引导与分区表不变，从上一版 16 MB 包升级只需写应用。<br>Changed rcS, NuttX UART2 configuration, `board.h`, `sensors.px4board`, board `init.c` (flash storage init), `pwm_servo.c`, airframe scripts and `accelerometer_calibration.cpp` (one temporary `[caldbg]` calibration diagnostic STATUSTEXT is kept for the next calibration session). Built in a clean build directory (`Build datetime: Nov 29 2026 04:53:26`). Bootloader and partition table unchanged; upgrading from the previous 16 MB package only needs the application. |
| 默认值<br>Default | `SER_TEL1_BAUD 115200`、`EKF2_PREDICT_US 20000`、`IMU_GYRO_RATEMAX 250`、`PWM_MAIN_TIM0/TIM1 16000`、`SYS_AUTOSTART 4001`，均由 rcS 的 `param set-default` 每次启动写入；用户 `param save` 过的值（flash 存储）优先。PSRAM 保持关闭。<br>`SER_TEL1_BAUD 115200`, `EKF2_PREDICT_US 20000`, `IMU_GYRO_RATEMAX 250`, `PWM_MAIN_TIM0/TIM1 16000` and `SYS_AUTOSTART 4001` are applied with `param set-default` on every boot; values the user saved to the flash store take precedence. PSRAM stays off. |

## 串口与地面站设置 / Serial ports and ground-station setup

| 端口<br>Port | 设备<br>Device | 用途 / 参数<br>Use / parameters |
|---|---|---|
| UART0 | `/dev/ttyS0`（TX43/RX44） | NSH 控制台；不在 MAVLink 表里。<br>NSH console; not in the MAVLink table. |
| UART1 | `/dev/ttyS1`（TX17/RX18） | GPS，`GPS_1_CONFIG=201`（GPS1）时由 rcS 启动，波特率 `SER_GPS1_BAUD`（默认 0 = Auto，可选 115200 等）；也可把某个 `MAV_n_CONFIG` 设为 201 改作 MAVLink（此时 GPS 与 MAVLink 不能同时占用）。<br>GPS: started when `GPS_1_CONFIG=201` (GPS1), baud `SER_GPS1_BAUD` (default 0 = Auto); a MAVLink row may take the GPS port instead (`MAV_n_CONFIG=201`), then GPS cannot share it. |
| UART2 | `/dev/ttyS2`（TX2/RX12） | TEL1（“TELEM 1”）：默认 `MAV_0_CONFIG=101` 起 MAVLink 实例，波特率 `SER_TEL1_BAUD`（默认 115200）。<br>TEL1 ("TELEM 1"): MAVLink instance with the default `MAV_0_CONFIG=101`, baud `SER_TEL1_BAUD` (default 115200). |
| USB | `/dev/ttyACM0` | USB-Serial/JTAG CDC，MAVLink 实例（不受串口页控制，始终启动）。QGC 直连 COM 口会拉 DTR/RTS 导致芯片复位，台架请用仓库工具 `mavlink_udp_bridge.py` 走 UDP。<br>USB-Serial/JTAG CDC MAVLink instance (not controlled by the Serial page, always started). QGC opening the COM port drives DTR/RTS and resets the chip; on the bench use the repo tool `mavlink_udp_bridge.py` over UDP. |

地面站“串口”页的三行分别对应 `MAV_0/1/2_CONFIG`：0 = Disabled、101 = TELEM 1（本板 UART2）、201 = GPS 1（UART1）。选中端口后，右侧波特率对应 `SER_TEL1_BAUD` / `SER_GPS1_BAUD`。改完重启生效。  
The three rows on the ground station's Serial page map to `MAV_0/1/2_CONFIG`: 0 = Disabled, 101 = TELEM 1 (UART2 here), 201 = GPS 1 (UART1). The baud next to the port is `SER_TEL1_BAUD` / `SER_GPS1_BAUD`. Changes take effect after a reboot.

## 参数与机架选择怎么用 / Using parameters and airframe selection

- 参数共 **1171** 个；上电约 **810** 个“已使用”，地面站只看到这些（加哈希项，2026-11-29 实测 812 条 `PARAM_VALUE`）。`SYS_AUTOCONFIG` 现在也在其中。  
  **1171** parameters are compiled in, about **810** used at boot, which is what a GCS sees (plus the hash entry; 812 `PARAM_VALUE` messages measured 2026-11-29). `SYS_AUTOCONFIG` is now included.
- 改参数后 `param save`（地面站写参数会自动保存）即落入 flash；重启保留。整表是 `/mnt/params/params.txt` 一个文件。  
  After a change, `param save` (a GCS write is saved automatically) writes the flash store; the value survives a reboot. The whole table is the single file `/mnt/params/params.txt`.
- 机架：`param set SYS_AUTOSTART 8001` + `param save` 后重启即生效（4001 四轴 X 默认、6001 六轴 X、8001 八轴 X、11001 六轴共轴、12001 八轴共轴、4099 自定义）。恢复默认：`SYS_AUTOCONFIG=1` 后重启，执行 `param reset_all`（保留校准与机架）。  
  Airframe: set `SYS_AUTOSTART` and `param save`, then reboot (4001 quad X default, 6001 hexa X, 8001 octo X, 11001 hexa coax, 12001 octo coax, 4099 custom). To reset to defaults, set `SYS_AUTOCONFIG=1` and reboot; `param reset_all` runs with calibration and airframe preserved.

## 镜像内嵌身份 / Identity embedded in the image（`ver all`）

`HW arch: OPENBL_ESP32S3`、`PX4 version: 1.16.0 c0 (17825984)`、`git-hash 090e22da…`、`git-branch openbl-esp32s3-diag1`（固定源码的编译期分支标签，不是目标名）、`Build variant: sensors`、`NuttX 12.10.0`、`GNU GCC 13.2.0`、`Build datetime: Nov 29 2026 04:53:26`、`MCU: ESP32S3, rev. A`。  
`HW arch: OPENBL_ESP32S3`, `PX4 version: 1.16.0 c0 (17825984)`, `git-hash 090e22da…`, `git-branch openbl-esp32s3-diag1` (the pinned source's compile-time branch label, not the target name), `Build variant: sensors`, `NuttX 12.10.0`, `GNU GCC 13.2.0`, `Build datetime: Nov 29 2026 04:53:26`, `MCU: ESP32S3, rev. A`.

## 启动顺序 / Boot sequence

`STARTUP.txt`（从本镜像的板子读回）依次执行：`dataman start -r` → `SYS_AUTOCONFIG` 复位判断（`param reset_all`）→ `sleep 5` → 向 `/dev/ttyACM0` 写一行启动文本 → `param set-default SER_TEL1_BAUD 115200` → 按 `MAV_0/1/2_CONFIG` 起串口 MAVLink 实例 → `mavlink start -d /dev/ttyACM0` → `IMU_GYRO_RATEMAX 250`、`EKF2_PREDICT_US 20000` → MPU-60X0（I²C0 SDA11/SCL10，0x68）与 BMP280/SPL06（0x76/0x77）探测 → `sensors start` → GPS（`GPS_1_CONFIG=201` 时）→ `ekf2 start` → 机架脚本与 `PWM_MAIN_FUNCn`、`PWM_MAIN_TIM0/TIM1` → `rc_update`/`manual_control`/`commander`/`pwm_out` → `rc.vehicle_setup` → `navigator`/`load_mon` → `mavlink boot_complete`。  
`STARTUP.txt` (read back from this image's board) runs, in order: `dataman start -r` → the `SYS_AUTOCONFIG` reset check (`param reset_all`) → `sleep 5` → one line written to `/dev/ttyACM0` → `param set-default SER_TEL1_BAUD 115200` → serial MAVLink instances from `MAV_0/1/2_CONFIG` → `mavlink start -d /dev/ttyACM0` → `IMU_GYRO_RATEMAX 250`, `EKF2_PREDICT_US 20000` → MPU-60X0 and BMP280/SPL06 probes → `sensors start` → GPS (when `GPS_1_CONFIG=201`) → `ekf2 start` → airframe script and `PWM_MAIN_FUNCn`/`PWM_MAIN_TIM0/TIM1` → `rc_update`/`manual_control`/`commander`/`pwm_out` → `rc.vehicle_setup` → `navigator`/`load_mon` → `mavlink boot_complete`.

## 实测（2026-11-29）/ Measured (2026-11-29)

| 项目<br>Item | 实测值<br>Measured |
|---|---|
| 参数持久化<br>Parameter persistence | `param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → 复位 → `2.7500`；整包应用重刷到 `0x10000` 后仍为 `2.7500`（参数分区未被擦除）。`openbl_diag storage` 返回 `spiflash/mtd/mount = 0/0/0`。<br>`param set MPC_Z_VEL_MAX_UP 2.75` → `param save` → reset → `2.7500`; still `2.7500` after re-flashing the application at `0x10000` (the params partition is not erased). `openbl_diag storage` returns `spiflash/mtd/mount = 0/0/0`. |
| 设备节点<br>Device nodes | `ls /dev`：`ttyS0`、`ttyS1`、`ttyS2`、`ttyACM0`、`mtdparams`。<br>`ls /dev`: `ttyS0`, `ttyS1`, `ttyS2`, `ttyACM0`, `mtdparams`. |
| MAVLink 实例<br>MAVLink instances | `mavlink status`：instance #0 `serial (/dev/ttyS2 @115200)`，速率上限 1200 B/s（`MAV_0_RATE` 默认）；instance #1 `USB CDC (/dev/ttyACM0 @2000000)`，上限 100000 B/s。两个实例 `mode: Normal`。<br>`mavlink status`: instance #0 `serial (/dev/ttyS2 @115200)` capped at 1200 B/s (`MAV_0_RATE` default); instance #1 `USB CDC (/dev/ttyACM0 @2000000)` capped at 100000 B/s. Both `mode: Normal`. |
| 串口参数<br>Serial parameters | `SER_TEL1_BAUD = 115200`（已使用）、`SER_GPS1_BAUD = 0`（Auto，已使用，可改 115200 等）；`MAV_1_CONFIG`/`MAV_2_CONFIG` 默认 0（Disabled），可选 101/201；`MAV_0_CONFIG = 101`（已使用）。<br>`SER_TEL1_BAUD = 115200` (used), `SER_GPS1_BAUD = 0` (Auto, used, changeable), `MAV_1_CONFIG`/`MAV_2_CONFIG` default 0 (Disabled) with choices 101/201, `MAV_0_CONFIG = 101` (used). |
| `SYS_AUTOCONFIG` | 已出现在 `PARAM_VALUE` 导出列表中（此前缺失，地面站因此告警）。<br>Present in the exported `PARAM_VALUE` list (previously missing, which caused the GCS warning). |
| CPU | 45 秒时 `cpuload.load ≈ 0.25`、`ram_usage ≈ 0.53`（两个 MAVLink 实例运行中）；EKF 250 Hz 时同一板约 1.0。<br>`cpuload.load ≈ 0.25`, `ram_usage ≈ 0.53` at 45 s with both MAVLink instances running; about 1.0 with the 250 Hz EKF on the same board. |
| 传感器<br>Sensors | `listener sensor_accel` / `sensor_gyro` 正常出数（device_id 2385929，I²C0 0x68，MPU-6050/6500 类），`error_count 0`。<br>`listener sensor_accel` / `sensor_gyro` publish normally (device_id 2385929, I²C0 0x68, MPU-6050/6500-class), `error_count 0`. |
| 会话稳定性<br>Session stability | 多次主机会话（每次打开 COM68 都会复位芯片，约 10.5 s 后首个心跳）均能执行 `ver all`、`mavlink status`、`param show`、`listener`、`cat /etc/init.d/rcS`。长会话偶见 USB 文本夹杂噪声字节，属 CDC 台架现象，不影响 MAVLink。<br>Every host session (opening COM68 resets the chip; first heartbeat ≈10.5 s later) ran `ver all`, `mavlink status`, `param show`, `listener` and `cat /etc/init.d/rcS`. Long sessions occasionally show noise bytes in the USB text console — a CDC bench artefact that does not affect MAVLink. |

上一版（2026-11-28）的复验仍成立：122 秒会话 90 个心跳、815 条 `PARAM_VALUE`、按名/按索引读参、写入应答、3 条 NSH 命令全部通过；本版在此基础上加入参数持久化与 TEL1。  
The previous revision's acceptance (2026-11-28) still holds: 90 heartbeats in a 122 s session, 815 `PARAM_VALUE`, reads by name and index, write acknowledgement, three NSH commands. This revision adds persistence and TEL1 on top.

## 刷写 / Flashing

```sh
python -m esptool --chip esp32s3 --port <PORT> --before default-reset --after hard-reset \
  write-flash 0x0 bootloader-16m-qio.bin 0x8000 partition-table-16m.bin 0x10000 openbl_esp32s3_sensors.bin
```

从上一版 16 MB 包升级**只需写应用**（`0x10000`），引导与分区表未变，参数分区不会被擦除。从旧的 4 MB 包升级时三个文件都要写，不能混用。用 USB-JTAG 刷完后若芯片停在 ROM 下载模式（应用不跑、无心跳），拔插 USB 或按 EN 断电重启。  
Upgrading from the previous 16 MB package only needs the application (`0x10000`); bootloader and partition table are unchanged and the params partition is not erased. Upgrading from the old 4 MB package requires all three files and they must not be mixed. If the chip stays in ROM download mode after a USB-JTAG flash, unplug/replug USB or press EN.

## 边界与不兼容 / Limits and incompatibilities

- **WiFi 不在本包内**：WiFi 目标能编译、链接、注册 `wlan0` 并配置 IP，但 STA 关联与 SoftAP 启动会卡在 Espressif 供应商库内（100% CPU 不返回），判定为该 NuttX 12.10 端口与 HAL 5.1 供应商库不兼容；工作已暂停，待另行通知。下一步是对齐 HAL 版本或外挂 WiFi 模块。  
  **WiFi is not in this package**: the WiFi target builds, links, registers `wlan0` and takes an IP, but STA association and SoftAP start spin at 100 % CPU inside the Espressif vendor libraries; taken as an incompatibility between this NuttX 12.10 port and the HAL 5.1 vendor libs. Work is paused. Next: align the HAL version or use an external WiFi module.
- 无罗盘（与 IMU/气压计共用 I²C0）、无 SD 卡、无 CAN 收发器、无 OSD/相机接口；PSRAM 存在但保持关闭（作系统堆会让 EKF 慢一倍）。  
  No compass (shares I²C0 with the IMU/barometer), no SD slot, no CAN transceiver, no OSD/camera interface; PSRAM present but disabled (as a system heap it halves EKF speed).
- 无解锁路径、未做完整传感器校准、未试飞；`attitude: 1` 只说明 EKF2 有 IMU 输入。校准里暂时保留一行 `[caldbg]` STATUSTEXT 便于排查，校准稳定后移除。  
  No arming path, no full sensor calibration, not flown; `attitude: 1` only means EKF2 has IMU input. One temporary `[caldbg]` STATUSTEXT remains for calibration debugging and will be removed once calibration is settled.
- 主机侧：QGC 直接打开 COM 口会驱动 DTR/RTS 使芯片复位；台架请用 `mavlink_udp_bridge.py`（USB→UDP 14550）。Windows 上不要清空接收缓冲（`PurgeComm PURGE_RXCLEAR`），会让链路静默。  
  Host-side: QGC opening the COM port drives DTR/RTS and resets the chip; use `mavlink_udp_bridge.py` (USB→UDP 14550) on the bench. On Windows do not purge the receive buffer (`PurgeComm PURGE_RXCLEAR`) — it silences the link.
- 早期 [diag1 固件包](../OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md)仍是 4 MB 布局，本包的 16 MB 引导/分区表不要与 diag1 文件混用。  
  The earlier [diag1 package](../OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md) still uses the 4 MB layout; do not mix this package's 16 MB bootloader/partition table with diag1 files.
