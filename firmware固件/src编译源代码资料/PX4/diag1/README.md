# OpenblESP32S3 · PX4 diag1

**阶段：[本地 diag1 固件包](../../../built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md)已完成并在实板启动。** 199,248 字节应用、ELF、引导及分区表均已核验，10 个函数与 ELF 逐字节一致；应用已刷入本机 ESP32-S3 并完成上电启动，USB CDC 上直接出现 NSH，`ver all`、`openbl_diag time`、`openbl_diag whoami`、`uorb status`、`ps` 均已实测。**未试飞。** 这是无电机输出的台架诊断目标，不是四轴飞行固件。  
**Status: the [local diag1 package](../../../built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/README.md) is complete and booted on hardware.** The 199,248-byte app, ELF, bootloader and partition table were verified and ten functions matched the ELF byte-for-byte. The app was flashed to this ESP32-S3 and power-cycled: NSH appears directly on the USB CDC port, and `ver all`, `openbl_diag time`, `openbl_diag whoami`, `uorb status` and `ps` were measured. **Not flown.** This is a motor-inert bench diagnostic, not quad flight firmware.

## 交付检查 / Delivery checks

- **源码与构建分开验收：** [源码清单](SOURCE-SHA256SUMS)逐项列出当前源码和构建补丁的 SHA-256，不含编译产物。补丁能应用并不等于已链接出可启动镜像。  
  **Source versus build:** the [source manifest](SOURCE-SHA256SUMS) records a SHA-256 for each current source and build-patch input, not compiled outputs. Applying the patches does not prove that an image linked or boots.
- **构建产物入库条件：** 检查 S3 镜像头、应用与 ELF 对应关系、内部校验、分区容量及同批文件的 SHA-256；核对启动脚本和内置命令没有引入电机输出。只将通过校验的本板包放入[预编译目录](../../../built已编译固件/PX4/)，不以社区镜像填充该目录。  
  **Before archiving:** verify the S3 header, correspondence between app and ELF, image integrity, partition fit and SHA-256 of the files; check the startup script and builtin commands for unexpected actuator output. Put only a verified Openbl package in the [prebuilt directory](../../../built已编译固件/PX4/), never a substitute community binary.
- **实板验收（本机，2026-11-27）：** USB 控制台启动、HRT 走时（20 ms 睡眠 +20271~20742 µs）和 IMU 身份读取（`WHO_AM_I=0x68`，设备 `0x68`、寄存器 `0x75`、I²C0 SDA11/SCL10 100 kHz）均已实测。`0x68` 是总线地址读数，仍不代表具体型号；复位电平与试飞仍未验证。  
  **Hardware check (this board, 2026-11-27):** USB console boot, HRT progression (+20271–20742 µs across a 20 ms sleep) and the IMU identity read (`WHO_AM_I=0x68` on device `0x68`, register `0x75`, I²C0 SDA11/SCL10 at 100 kHz) were measured. `0x68` is a bus read, not a part number; reset-time pin levels and flight readiness remain unverified.

**构建修正与证据 / Build fixes and evidence**

- [架构配置](overlay/boards/openbl/esp32s3/nuttx-config/nsh/defconfig)明确给出 `CONFIG_ARCH="xtensa"` 和 `CONFIG_ARCH_CHIP="esp32s3"`。NuttX 在第一次 `olddefconfig` 前就用这两个值创建头文件链接。修正后实际配置选择了 `CONFIG_BUILD_FLAT=y`，Ninja 从先前的第 7 项走到第 356/357 项（最终链接）。[0003](patches/0003-diag1-reject-incomplete-nuttx-config.patch)使 diag1 在配置错误时直接报错。  
  The [defconfig](overlay/boards/openbl/esp32s3/nuttx-config/nsh/defconfig) supplies the architecture strings before NuttX creates its header links. The corrected build selected `CONFIG_BUILD_FLAT=y` and progressed from step 7 to final linking (356/357). [0003](patches/0003-diag1-reject-incomplete-nuttx-config.patch) surfaces `olddefconfig` errors at configure time.
- 最终链接原先报 `param_init`、`param_control_autosave`、`px4_task_spawn_cmd` 未定义。三个函数实际都在已编好的静态库中，只是被调用时链接器已经扫过这些库。对同一批目标文件把原有归档扫描组延长到最后一个库，ELF 与应用均成功生成；没有替换函数、忽略未解析符号或增加飞行模块。[0004](patches/0004-diag1-rescan-static-archives-at-final-link.patch)把这个顺序写回 diag1 专用 CMake 规则。该补丁已对固定源码零模糊试应用；本次实际产物来自重跑末步链接，并非声称所有步骤在应用 0004 后从零重编。  
  Final linking initially reported `param_init`, `param_control_autosave` and `px4_task_spawn_cmd` as undefined. Their definitions were present in already-built archives searched too early. Extending the original rescan group through the final archive linked the same objects and produced the ELF and application. No stubs, unresolved-symbol suppression or flight modules were added. [0004](patches/0004-diag1-rescan-static-archives-at-final-link.patch) records that ordering for the diag1 CMake target and dry-applied with zero fuzz. The actual image is from the verified final-link rerun, not a claimed clean rebuild after applying 0004.
- **控制台改为 USB-Serial/JTAG（2026-11-27 实板修正）：** 原配置把 NSH 控制台放在 UART0（TX43/RX44），本机只有原生 USB 口时看不到任何输出，误判为"刷了不开机"。现改为 `CONFIG_ESP32S3_USBSERIAL=y` + `CONFIG_OTHER_SERIAL_CONSOLE=y`、`CONFIG_SYSLOG_DEVPATH="/dev/console"`、`CONFIG_UART0_SERIAL_CONSOLE` 关闭；UART0 仍作为 `/dev/ttyS0` 保留。`include/board.h` 的编译期守卫相应放宽为"UART0 或 OTHER_SERIAL_CONSOLE 二选一"，并强制 USB 控制台必须选 `ESP32S3_USBSERIAL`。  
  **Console moved to USB-Serial/JTAG (board-verified fix, 2026-11-27):** the console was on UART0 (TX43/RX44), so a USB-only setup showed nothing and looked like a dead flash. It now selects `CONFIG_ESP32S3_USBSERIAL=y` + `CONFIG_OTHER_SERIAL_CONSOLE=y`, routes syslog to `/dev/console` and disables `CONFIG_UART0_SERIAL_CONSOLE`; UART0 stays available as `/dev/ttyS0`. The compile-time guard in `include/board.h` now accepts either console and requires `ESP32S3_USBSERIAL` for the USB one.
- **刷完必须断电重启：** esptool 走 USB-JTAG 刷写后芯片停在 ROM 下载模式（`GPIO_STRAPPING` 只读，无法软件退出），需拔插 USB 或按 EN；否则不会启动应用。  
  **A power cycle is mandatory after flashing:** over USB-JTAG the ROM stays in download mode (`GPIO_STRAPPING` is read-only), so unplug/replug USB or press EN, otherwise the app never runs.
- 编译端应用 SHA-256：`c56577ba2c39348a37f1def3ddb8450c4ba614c114f1389427d3c0fc324133ce`；ELF SHA-256：`f3d678fc39c9aaaa3a8c57f8e3dc6e5319f0d7b0a42a07f24c5e1f076e6bf4cb`。同一源码树从零重编（357/357 步）得到的镜像仅在嵌入构建时间与附加哈希上相差 41 字节，入口、分段、10 个函数与 CROMFS 完全一致。链接器仍提示一个 `LOAD` 段拥有 RWX 权限。  
  Build-side SHA-256: app `c56577ba2c39348a37f1def3ddb8450c4ba614c114f1389427d3c0fc324133ce`, ELF `f3d678fc39c9aaaa3a8c57f8e3dc6e5319f0d7b0a42a07f24c5e1f076e6bf4cb`. A from-scratch rebuild of the same tree (357/357 steps) differs from the shipped image by 41 bytes, all in embedded build time and the appended hash; entry, segments, the ten verified functions and the CROMFS blob are identical. The linker still warns of one RWX `LOAD` segment.

## 此目标做什么 / What the target does

| 功能<br>Feature | diag1 的设计<br>Diagnostic configuration |
|---|---|
| 控制台<br>Console | 原生 USB-Serial/JTAG 的 CDC 口（VID:PID `303A:1001`，`Interface 0`），115200 8N1，插上 USB 即可看到 NSH；不是 QGC 的 MAVLink 接口。UART0 仍保留为 `/dev/ttyS0`（TX=GPIO43、RX=GPIO44，115200 8N1，无流控），可外接 3.3 V TTL 旁路。<br>USB-Serial/JTAG CDC (`VID:PID 303A:1001`, `Interface 0`) at 115200 8N1 — NSH appears as soon as USB is plugged in; not a QGC MAVLink interface. UART0 stays available as `/dev/ttyS0` (TX GPIO43 / RX GPIO44, 115200 8N1, no flow control) for a 3.3 V TTL tap. |
| 启动<br>Boot | [专用 rcS](overlay/ROMFS/openbl_esp32s3_diag/init.d/rcS)只显示版本、HRT 时间和 uORB 状态。不启动默认固定翼、传感器探测、解锁或执行器。<br>The [dedicated rcS](overlay/ROMFS/openbl_esp32s3_diag/init.d/rcS) reports version, HRT time and uORB status. It does not start a fixed-wing airframe, sensor probes, arming or actuators. |
| IMU 识别<br>IMU identification | 手动 `openbl_diag whoami`：PX4 逻辑总线 1 → 硬件 I²C0，SDA11/SCL10，100 kHz；只读设备 `0x68`、寄存器 `0x75` 一字节。不扫描总线、不写传感器配置、不宣称已识别型号或产生 IMU 数据流。[实现](overlay/boards/openbl/esp32s3/src/openbl_diag.c)。<br>Manual `openbl_diag whoami`: PX4 logical bus 1 maps to hardware I²C0, SDA11/SCL10 at 100 kHz. Reads one byte from device `0x68`, register `0x75`. No scan, configuration write, identified part or IMU stream is implied. [Implementation](overlay/boards/openbl/esp32s3/src/openbl_diag.c). |
| 输出与存储<br>Outputs and storage | 不包含 PWM/LEDC、MCPWM、飞控解锁、参考板 SPI/SD/LED 或 Wi-Fi。参数仅 RAM，不注册参考板的原始 MTD 参数区。软件不初始化电机引脚不等于实物复位电平已测量，第一次接板仍应断开电机动力。<br>No PWM/LEDC, MCPWM, arming, reference-board SPI/SD/LED or Wi-Fi. Parameters are RAM-only: no raw MTD parameter area. Omitting motor-pin initialization is not a measurement of reset-time pin levels; keep motor power disconnected at first bring-up. |

## 源码与构建入口 / Sources and build entry

- [板级目录](overlay/boards/openbl/esp32s3/) · [NuttX 配置](overlay/boards/openbl/esp32s3/nuttx-config/nsh/defconfig) · [ROMFS](overlay/ROMFS/openbl_esp32s3_diag/) · [构建补丁](patches/) · [版本锁定](upstream-lock.json) · [源码 SHA-256](SOURCE-SHA256SUMS)。  
  [Board sources](overlay/boards/openbl/esp32s3/) · [NuttX defconfig](overlay/boards/openbl/esp32s3/nuttx-config/nsh/defconfig) · [ROMFS](overlay/ROMFS/openbl_esp32s3_diag/) · [Build patches](patches/) · [Upstream pins](upstream-lock.json) · [Source checksums](SOURCE-SHA256SUMS).
- 基线是社区 [PX4 `v1.16.0-rc1`](https://github.com/w2016561536/PX4-Autopilot/tree/090e22da07d36507529ec359ac8e8249f49ecf3e)，不是官方 S3 飞控支持。NuttX `75819a38`、apps `8ff533be`、Espressif HAL `65d20bfe`，不要按同名分支的最新提交替代。为本目标准备独立源码树，保持其他机型的源码和生成物不动。  
  Base: the [community `v1.16.0-rc1` fork](https://github.com/w2016561536/PX4-Autopilot/tree/090e22da07d36507529ec359ac8e8249f49ecf3e), not an officially supported S3 flight controller. Pin NuttX `75819a38`, apps `8ff533be`, and the Espressif HAL `65d20bfe`; do not substitute branch tips. Use an isolated source tree so other boards' sources and build outputs remain untouched.
- 在已核对提交的全新 Git-free 导出树中，各仓库根目录均提供 `.git-revision`，PX4 根目录的 `.openbl-source-tag` 为 `v1.16.0-rc1`，NuttX HAL 按其 `Make.defs` 放入 `arch/xtensa/src/esp32s3/esp-hal-3rdparty`。[apply_overlay.py](apply_overlay.py) 校验必要版本标记并应用增量和板级文件；不会下载或写入飞控。配置/编译及最终镜像验证是独立步骤。  
  In a fresh, verified Git-free source export each repo has a `.git-revision`; the PX4 root's `.openbl-source-tag` is `v1.16.0-rc1`. Place the HAL at `arch/xtensa/src/esp32s3/esp-hal-3rdparty` in NuttX as required by its `Make.defs`. [apply_overlay.py](apply_overlay.py) checks the required markers and installs the patches/overlay. It does not download or flash. Configuration, compilation and image verification are separate steps.

```sh
python3 /path/to/diag1/apply_overlay.py /path/to/private/PX4-Autopilot
cmake -S /path/to/private/PX4-Autopilot -B /path/to/private/build-diag1 -G Ninja -DCONFIG=openbl_esp32s3_diag
cmake --build /path/to/private/build-diag1 --target openbl_diag_bin --parallel 8
```

命令针对具备 Xtensa S3 GCC、`xtensa-esp-elf-ld`、PX4/NuttX 工具和 `esptool.py` 的构建主机。诊断目标请求的是 ESP 应用，不伪造 QGC uploader 板号，不用通用 `.px4` 代替。  
The commands require the S3 Xtensa compiler, `xtensa-esp-elf-ld`, PX4/NuttX host tools and `esptool.py`. The diagnostic target requests an ESP application, not an invented QGC uploader board ID or a generic `.px4` package.

## 避免与 APM 分区混用 / Do not mix PX4 and APM layouts

以[本包地址清单](../../../built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/flash-layout.json)为准。[固定提交的参考引导与分区文件](https://github.com/w2016561536/PX4-Autopilot/tree/090e22da07d36507529ec359ac8e8249f49ecf3e/boards/espressif/esp32s3/boot)与取回文件一致：二级引导位于 `0x0`（29,872 B，DOUT/80 MHz/4 MiB），查找 `0x8000` 的分区表；`factory` 从 `0x10000` 起，容量 `0x300000`。已核实本板应用头为 DIO/40 MHz/4 MiB，区分于引导头。本板实测：按此布局写入引导、分区表与应用后，断电重启可从 `0x10000` 的应用启动并进入 NSH。  
Use the [flash manifest for this package](../../../built已编译固件/PX4/OpenblESP32S3-diag1-v1.16.0-rc1-090e22da/flash-layout.json). The retrieved boot files match the [pinned reference files](https://github.com/w2016561536/PX4-Autopilot/tree/090e22da07d36507529ec359ac8e8249f49ecf3e/boards/espressif/esp32s3/boot): the 29,872-byte second-stage bootloader at `0x0` (DOUT/80 MHz/4 MiB) looks up the partition table at `0x8000`; `factory` starts at `0x10000`, size `0x300000`. The Openbl app header was verified as DIO/40 MHz/4 MiB, distinct from the bootloader header. This layout was exercised on the board: after writing bootloader, partition table and app, a power cycle boots the app at `0x10000` and reaches NSH.

**当前 APM 在 `0x10000` 放分区表、`0x20000` 放应用。** 在 APM 板上按 PX4 的 `0x10000` 写应用会覆盖 APM 分区表及后续数据，不能当成 APM 的普通升级。现有 APM 固件包不包含单板自己的 NVS、校准或参数备份。换栈前必须先在专用板测试，或完整备份原闪存/参数并确认可恢复；安全启动、加密或启用防回滚的设备不在本方案验证范围。  
**APM uses `0x10000` for its partition table and `0x20000` for its application.** Writing a PX4 app at `0x10000` to an APM installation would overwrite its partition table and subsequent data; it is not an ordinary APM update. Existing APM firmware packages do not contain the unit's NVS, calibration or saved parameters. Use a dedicated test board or take a verified recoverable full flash and parameter backup before changing firmware families. Secure-boot, encrypted and anti-rollback devices are outside this assessment.
