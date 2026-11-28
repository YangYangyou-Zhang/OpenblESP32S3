# OpenblESP32S3 · PX4 diag1 台架固件 / Bench firmware

**本板应用已编译、离线校验，并在本机实板上刷入启动：USB 口直接出 NSH，PX4 高精度时钟（HRT）、uORB 与板载 IMU 身份寄存器均实测正常。未试飞。** `openbl_esp32s3_diag` 不含 MAVLink、解锁或电机输出，不提供姿态闭环或飞行功能。

**Built for this board, verified offline, flashed and booted on the bench: NSH appears directly on the USB port, and the PX4 high-resolution timer (HRT), uORB and the IMU identity register were measured. Not flown.** `openbl_esp32s3_diag` contains no MAVLink, arming or motor output, and has no attitude control or flight capability.

**刷完必须断电重启 / A power cycle is required after flashing.** esptool 通过 USB-JTAG 刷完后芯片停留在 ROM 下载模式，ESP32-S3 无法用软件跳回 Flash 启动（`GPIO_STRAPPING` 只读），必须拔插 USB 或按 EN。否则表现为"刷了不开机"。
After flashing over USB-JTAG the chip stays in ROM download mode; ESP32-S3 cannot leave it in software (`GPIO_STRAPPING` is read-only), so unplug/replug USB or press EN. Otherwise it looks like "flashed but dead".

## 文件和分区 / Files and flash layout

| 文件 / File | 本包偏移 / Offset | 用途 / Purpose |
|---|---:|---|
| [bootloader.bin](bootloader.bin) | `0x00000` | 固定社区版本的二级引导，29,872 B，DOUT / 80 MHz / 4 MiB；不是本次重编产物。<br>Pinned community second-stage bootloader, 29,872 B, DOUT / 80 MHz / 4 MiB; not rebuilt for this package. |
| [partition-table.bin](partition-table.bin) | `0x08000` | 配套分区表，3,072 B；已校验内部 MD5，`factory` 大小为 `0x300000`。<br>Matching 3,072-byte partition table; internal MD5 verified, factory capacity `0x300000`. |
| [openbl_esp32s3_diag.bin](openbl_esp32s3_diag.bin) | `0x10000` | 本板诊断应用，199,248 B，DIO / 40 MHz / 4 MiB，入口 `0x40378c10`。不是从 `0x0` 写入的合并镜像。<br>Openbl diagnostic application, 199,248 B, DIO / 40 MHz / 4 MiB, entry `0x40378c10`. Not a merged image for `0x0`. |
| [openbl_esp32s3_diag.elf](openbl_esp32s3_diag.elf) | 不写入 / Do not flash | 带符号 ELF，供调试及比对应用机器码。<br>Symbol-bearing ELF for debugging and comparison against the flash image. |

**从 APM 切换不能只写 PX4 应用。** 当前 Openbl APM 的分区表恰在 `0x10000`，其应用从 `0x20000` 起；用本包应用覆盖 `0x10000` 会损坏现有 APM 布局及后续数据。优先用专用测试板；若必须换栈，先保存可恢复的完整 Flash 和本板参数。APM 固件包不能代替单板备份。本包按普通未加密、未开启安全启动的 4 MiB 参考布局核对；没有验证实物 Flash 容量或其他安全配置。

**Do not migrate from APM by writing the PX4 application alone.** The Openbl APM partition table lives at `0x10000` and its app starts at `0x20000`. Writing the PX4 app at `0x10000` would overwrite the APM table and following data. Prefer a dedicated board; before changing firmware families on an existing board, make a recoverable full flash and parameter backup. A generic APM package is not a backup of that unit. The checked reference layout is for ordinary unencrypted, non-secure-boot use with a 4 MiB flash profile; the fitted flash capacity and other security configurations have not been verified.

## 首次台架验收 / First bench check

1. 拆桨，断开电机动力。用板上原生 USB-C 口（USB-Serial/JTAG，VID:PID `303A:1001`）连电脑，控制台是其中的 `Interface 0` 虚拟串口，115200 8N1。这是 NSH 控制台，不是 QGC 的 MAVLink 链路。UART0 仍保留为 `/dev/ttyS0`（TX43/RX44，115200 8N1，无流控），可以外接 3.3 V TTL 旁路观察，但不是控制台。<br>Remove propellers and disconnect motor power. Use the native USB-C port (USB-Serial/JTAG, VID:PID `303A:1001`); the console is its `Interface 0` CDC port at 115200 8N1. This is an NSH console, not a QGC MAVLink link. UART0 remains available as `/dev/ttyS0` (TX43/RX44, 115200 8N1, no flow control) for a 3.3 V TTL tap, but it is not the console.
2. **刷完拔插一次 USB（或按 EN）**，再打开串口。预期横幅为 `OpenblESP32S3 PX4 diag1 | bench only | no motors`，随后进入 `nsh>`。启动脚本只查询硬件版本、HRT 和 uORB，不自动读 IMU。<br>**Unplug/replug USB once after flashing (or press EN)**, then open the port. Expected banner: `OpenblESP32S3 PX4 diag1 | bench only | no motors`, then `nsh>`. Startup reports the hardware version, HRT and uORB; it does not probe the IMU.
3. 在提示符下用 `ver all`、`openbl_diag time`、`uorb status`；手动运行 `openbl_diag whoami` 并记录整行结果。它通过硬件 I²C0（SDA11/SCL10、100 kHz）从设备 `0x68` 读取寄存器 `0x75` 的一个字节。设备地址不是型号；若得到 `0x00`、`0xFF` 或读失败，不要据此选择驱动。<br>At the prompt use `ver all`, `openbl_diag time`, `uorb status`; run `openbl_diag whoami` manually and record the full line. It reads one byte from register `0x75` of device `0x68` on hardware I²C0 (SDA11/SCL10, 100 kHz). The bus address is not a chip ID; do not select a driver from `0x00`, `0xFF`, or a failed read.

### 本机实测记录 / Measured on this board (2026-11-27)

| 项目 / Item | 结果 / Result |
|---|---|
| 启动 / Boot | USB CDC 上直接出 `nsh>`；`ps` 为 Idle_Task、lpwork、nsh_main、wq:manager、wq:lp_default |
| 版本 / Version | `ver all` → PX4 1.16.0 c0，分支 `openbl-esp32s3-diag1`，NuttX 12.10.0，GCC 13.2.0，构建 2026-11-27 21:53:56，MCU ESP32S3 rev. A |
| 时钟 / HRT | `openbl_diag time` → 20 ms 睡眠耗时 +20717 / +20742 / +20668 / +20271 µs（含调度开销，无停走） |
| IMU 身份 / IMU ID | `openbl_diag whoami` → `I2C0 100 kHz SDA11/SCL10 addr=0x68 reg=0x75 WHO_AM_I=0x68` |
| uORB | `uorb status` → 仅 `log_message`（诊断目标不启动传感器管线） |
| 执行器 / Actuators | 未启动任何电机输出；`extras/actuators.json.xz` 只是元数据 |

## 离线验证与来源 / Offline evidence and source

- [验证报告](build-verification.json)：镜像头、XOR 校验和、附加 SHA-256、分区容量和入口均已核对；10 个函数的机器码与 ELF 逐字节一致；CROMFS 映像（`g_cromfs_image`，15,254 B）与上一版已解码包哈希相同，启动脚本 5 行命令未变。解析后的 NuttX 配置确认 `CONFIG_ESP32S3_USBSERIAL=y`、`CONFIG_OTHER_SERIAL_CONSOLE=y`、`CONFIG_SYSLOG_DEVPATH="/dev/console"`、`CONFIG_UART0_SERIAL_CONSOLE` 未设置。链接器保留一项 `LOAD` 段 RWX 警告。<br>[Verification report](build-verification.json): image header, XOR checksum, appended SHA-256, slot fit and entry verified; ten functions match the ELF byte-for-byte; the 15,254-byte CROMFS image hashes identically to the previously decoded package, so the five startup commands are unchanged. The resolved NuttX config confirms the USB-Serial/JTAG console symbols. One linker warning about an RWX `LOAD` segment is recorded.
- 干净重编交叉验证：在同一源码树上从零构建（`build-diag-usb`，357/357 步）得到本包以外仅 41 字节不同的镜像——差异只在嵌入的构建日期/时间和镜像附加哈希，入口、全部分段、10 个函数与 CROMFS 完全一致。<br>Clean-rebuild cross-check: a from-scratch build of the same tree (`build-diag-usb`, 357/357 steps) differs from the shipped image in only 41 bytes — the embedded build date/time strings and the appended image hash; entry, all segments, the ten functions and the CROMFS blob are identical.
- 应用 SHA-256 / App SHA-256: `c56577ba2c39348a37f1def3ddb8450c4ba614c114f1389427d3c0fc324133ce`。 [完整校验清单 / Checksums](SHA256SUMS) · [分段地址清单 / Flash manifest](flash-layout.json) · [启动脚本 / Startup script](STARTUP.txt)。
- [本板源码与链接修正 / Board sources and link fix](../../../src编译源代码资料/PX4/diag1/README.md) · [依赖版本 / Dependency pins](source-revisions.json)。基于社区 PX4 `v1.16.0-rc1`（`090e22da`），不是官方发布的 S3 飞行固件。<br>Built from community PX4 `v1.16.0-rc1` (`090e22da`), not an upstream-released S3 flight controller image.
