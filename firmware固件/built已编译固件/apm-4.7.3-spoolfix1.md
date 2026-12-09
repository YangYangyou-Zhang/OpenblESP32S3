> 发布页 / Release: [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.3-spoolfix1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.3-spoolfix1)
>
> 本文件描述该版本发布包的内容、烧录方法与注意事项；固件文件不存放在本仓库，请从 Release 下载。文中相对链接指向仓库内的详细说明/验证文件。
> This document describes the release package, its flashing method and notes. The firmware files are not stored in this repository — download them from the release. Relative links point to the detailed documentation/evidence in this repository.

---

# OpenblESP32S3 · ArduCopter 4.7.3 · spoolfix1

**基于 [ArduPilot 正式标签 `Copter-4.7.3`](https://github.com/ArduPilot/ardupilot/releases/tag/Copter-4.7.3) 的 Openbl 定制台架固件，不是上游分发的本板二进制。已编译并校验，未刷板、未试飞。** 地面站版本应为 `ArduCopter V4.7.3 OpenblS3-spoolfix1 (d9c5097c)`。  
**Openbl bench build of the [official `Copter-4.7.3` tag](https://github.com/ArduPilot/ardupilot/releases/tag/Copter-4.7.3), not an upstream-distributed binary for this board. Built and verified, but not flashed or flown.** Expected ground station version: `ArduCopter V4.7.3 OpenblS3-spoolfix1 (d9c5097c)`.

## 修的是什么 / What this fixes

无 ESC 遥测时，原版将整个 `Copter::takeoff_check()` 编译为空函数。电机升到怠速后一直等它清除 `spoolup_block`，所以推油门不再提速、四路也不响应姿态差动。**0001 只让 ESC 专用状态与转速检查依赖遥测**，四轴保留通用放行流程及可用的 CPU 负载检查。没有修改混控矩阵、PID 或电机脚。另一个旧板补丁 0002 只保留首次启动的有刷 PWM 默认值，0003 只服务于构建工具。见[具体源码位置和逐项说明](../src编译源代码资料/APM/spoolfix1.md)。  
Without ESC telemetry, the original `Copter::takeoff_check()` compiled to an empty function. The motors reached idle and then waited indefinitely for it to clear `spoolup_block`: neither proportional throttle nor differential attitude commands reached the outputs. **Patch 0001 makes only the ESC-specific state and RPM check conditional on telemetry**, preserving normal spool-up handling and the CPU check where available. It does not change the mixer, PID gains or motor pins. Patch 0002 preserves the board’s existing first-boot brushed PWM default; 0003 affects only the build tools. See the [exact source locations and explanation](../src编译源代码资料/APM/spoolfix1.md).

## 烧录布局 / Flash layout

本次构建的目标是 `esp32s3Openbl` / `OpenblESP32S3drone`，Flash 配置为 8 MB、DIO、80 MHz。三份文件相互独立，**应用不能写到 `0x0`**。  
Target: `esp32s3Openbl` / `OpenblESP32S3drone`. Flash configuration: 8 MB, DIO, 80 MHz. These are three separate images. **Never write the application to `0x0`.**

| 文件<br>File | 地址<br>Offset |
|---|---:|
| `bootloader/bootloader.bin` — 二级引导 / bootloader | `0x0` |
| `partition_table/partition-table.bin` — 分区表 / partition table | `0x10000` |
| `ardupilot.bin` — **ArduCopter 应用 / application** | **`0x20000`** |

三个文件位于 `apm-4.7.3-spoolfix1` Release 包。The `apm-4.7.3-spoolfix1` Release package contains all three files. [固件下载 / Firmware downloads](README.md)

分区表与保留的 [beta7 修复版](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md)逐字节相同。已知板上是同样的引导与分区布局时，可以只更新 `factory` 应用；全套安装则使用本目录配套文件。升级前保存参数，不需要为这次升级整片擦除。见[本次烧录清单](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/flasher_args.json)和 [flash_args](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/flash_args)。  
The partition table is byte-identical to that of the retained [patched beta7](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md). An app-only `factory` update is an option if the installed bootloader and partition layout are known to match. For a full installation use this directory’s matched files. Back up parameters; a whole-chip erase is not required. See the [flash manifest](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/flasher_args.json) and [flash_args](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/flash_args).

## 实际验证 / Verification performed

- 固件描述符编码为 `4.7.3 / OFFICIAL (255)`，描述符中的字符串指针实际指向上述 `OpenblS3-spoolfix1` 标识。  
  The embedded version descriptor encodes `4.7.3 / OFFICIAL (255)` and points to the Openbl-specific runtime label above.
- 未修复的 4.7.3 无遥测四轴配置复现地面怠速锁定。补丁后四种配置共 **43/43** 项主机检查通过，本板配置为 **16/16**。最终应用中的 `Copter::takeoff_check()` 为 **164 字节**，与 ELF 对应代码逐字节一致。[回归记录](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/regression-results.txt) · [反汇编](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/takeoff_check.disasm.txt)。  
  The stock 4.7.3 non-telemetry test reproduced the idle lock. With the patch, all **43/43** host checks across four configurations passed, **16/16** for this board's configuration. The **164-byte** `Copter::takeoff_check()` in the app matches the ELF code byte for byte. [Regression results](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/regression-results.txt) · [Disassembly](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/takeoff_check.disasm.txt).
- 应用 **1,683,312 字节**，`factory` 分区 **3,145,728 字节**，剩余 **1,462,416 字节**。校验了两个 ESP 镜像的内部校验与附加 SHA-256、分区表 MD5、文件 SHA-256 和 ELF 摘要。  
  The app occupies **1,683,312 bytes** of the **3,145,728-byte** `factory` partition, leaving **1,462,416 bytes**. Both ESP image checksums and appended SHA-256 hashes, partition-table MD5, file SHA-256 hashes and the ELF digest were verified.

[校验清单 / SHA-256](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/SHA256SUMS) · [验证报告 / Verification report](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/build-verification.json) · [源码及依赖版本 / Source revisions](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/source-revisions.json) · [板级构建资料 / Board build inputs](../src编译源代码资料/APM/releases/4.7.3/README.md)

## 首次台架确认 / First bench check

拆桨、断开电机动力，先只给飞控供电。先看 `RC_CHANNELS` 杆量连续变化，再在正常解锁的 `STABILIZE` 中观察四路 `SERVO_OUTPUT_RAW` 是否随油门连续变化、随横滚/俯仰产生差动。测引脚波形与失控响应后再考虑接电机；不要用电机测试页代替这条正常控制链。  
Remove the props and disconnect motor power. First verify continuous stick inputs in `RC_CHANNELS`. Then, in normally armed `STABILIZE`, check for continuous throttle and differential roll/pitch commands in `SERVO_OUTPUT_RAW`. Check pin waveforms and failsafe behavior before connecting motors; the motor-test page is not a substitute for the normal control path.
