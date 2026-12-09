> 发布页 / Release: [GitHub](https://github.com/YangYangyou-Zhang/OpenblESP32S3/releases/tag/apm-4.7.0-beta7-spoolfix1) · [Gitee](https://gitee.com/zhangyangyangyou/OpenblESP32S3/releases/tag/apm-4.7.0-beta7-spoolfix1)
>
> 本文件描述该版本发布包的内容、烧录方法与注意事项；固件文件不存放在本仓库，请从 Release 下载。文中相对链接指向仓库内的详细说明/验证文件。
> This document describes the release package, its flashing method and notes. The firmware files are not stored in this repository — download them from the release. Relative links point to the detailed documentation/evidence in this repository.

---

# OpenblESP32S3 · ArduCopter spoolfix1

**旧修复版，仅供台架对照；新测试优先用 [4.7.3 修复版](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md)。** 本包版本为 `ArduCopter V4.7.0-beta7 OpenblS3-spoolfix1 (97775f82)`。修复使无 ESC 遥测的四轴在适用检查通过后也能退出地面怠速；没有修改混控算法。见[故障原因与补丁位置](../src编译源代码资料/APM/spoolfix1.md)。本包未刷板、未试飞。  
**Older fixed build for bench comparison; use the [4.7.3 fixed build](APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md) for new tests.** This package reports `ArduCopter V4.7.0-beta7 OpenblS3-spoolfix1 (97775f82)`. The fix lets a multicopter without ESC telemetry leave ground idle when its applicable checks pass; the mixer itself was not changed. See the [root cause and patch locations](../src编译源代码资料/APM/spoolfix1.md). This package has not been flashed or flown.

## 镜像与偏移 / Images and offsets

目标板为 `esp32s3Openbl`，板名 `OpenblESP32S3drone`，ESP32-S3 / 8 MB Flash / DIO / 80 MHz。这是三个独立文件，不是整片合并镜像。  
Target `esp32s3Openbl`, board name `OpenblESP32S3drone`, ESP32-S3 / 8 MB flash / DIO / 80 MHz. These are separate files, not a merged whole-flash image.

| 本次构建文件<br>File from this build | 地址<br>Offset |
|---|---:|
| `bootloader/bootloader.bin` — 引导 / bootloader | `0x0` |
| `partition_table/partition-table.bin` — 分区表 / partition table | `0x10000` |
| `ardupilot.bin` — **应用程序 / application** | **`0x20000`** |

三个文件位于 `apm-4.7.0-beta7-spoolfix1` Release 包。The `apm-4.7.0-beta7-spoolfix1` Release package contains all three files. [固件下载 / Firmware downloads](README.md)

**不要把应用写到 `0x0`。** 若已确认板上引导和分区与本包匹配，可只更新 `factory` 应用；首次完整安装使用本目录的三份配套文件。烧录前先保存参数，不需要为这次更新整片擦除。以[本次地址清单](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/flasher_args.json)和 [flash_args](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/flash_args) 为准。  
**Never write the application at `0x0`.** An app-only `factory` update is an option if the installed bootloader and partition layout are known to match. For a complete installation use this directory’s matched three files. Back up parameters first; a whole-chip erase is not required for this update. See [this build’s manifest](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/flasher_args.json) and [flash_args](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/flash_args).

## 验证 / Verification

- 主机回归 43/43 项通过；本板对应的无遥测四轴配置为 16/16。最终 `.bin` 中 `Copter::takeoff_check()` 为 164 字节，与 ELF 中该函数逐字节一致；原版只有 5 字节。  
  All 43 host checks passed, including all 16 in this board's multicopter configuration without ESC telemetry. The 164-byte `Copter::takeoff_check()` in the flash image matches the corresponding ELF code byte for byte; the original was a 5-byte stub.
- 应用 1,683,680 字节，`factory` 分区剩余 1,462,048 字节。镜像内部校验、附加 SHA-256 及分区表 MD5 均已验证。[校验清单](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/SHA256SUMS) · [构建校验报告](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/build-verification.json) · [函数反汇编](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/takeoff_check.disasm.txt) · [依赖版本](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/source-revisions.json)。  
  Application size: 1,683,680 bytes; free in the `factory` partition: 1,462,048 bytes. Image checksums, appended SHA-256 hashes and the partition MD5 were verified. [Checksums](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/SHA256SUMS) · [Build verification](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/build-verification.json) · [Function disassembly](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/takeoff_check.disasm.txt) · [Dependency revisions](APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/source-revisions.json).

首次测试请**拆桨并断开电机动力**：先看 `RC_CHANNELS` 油门连续变化，再看正常自稳、正常解锁时 `SERVO_OUTPUT_RAW` 是否离开怠速；再验证横滚/俯仰产生差动。不要用电机测试页代替正常控制流程。见[台架验收步骤](../src编译源代码资料/APM/spoolfix1.md)。  
For first tests **remove the props and disconnect motor power**. Verify continuous throttle input in `RC_CHANNELS`, then check that `SERVO_OUTPUT_RAW` leaves idle when normally armed in Stabilize and that roll/pitch requests produce differential commands. The motor-test page does not exercise this control path. See the [bench checklist](../src编译源代码资料/APM/spoolfix1.md).
