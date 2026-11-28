# 补丁脚本：变换记录 / Patch scripts: the recorded transformations

这些脚本是把固定 fork（`090e22da`）加 diag1 之后的源码改成 sensors/gcs 目标所用源码的**实际变换**。构建服务器上的源码树不是 Git 仓库，无法给出 `git diff`；每个脚本都以精确原文为锚点做替换：锚点不唯一或找不到时直接报错退出，不写半成品。  
These scripts are the **actual transformations** that turned the pinned fork (`090e22da`) plus diag1 into the sources used for the sensors/gcs targets. The build tree was not a Git repository, so no `git diff` exists; each script replaces exact anchor text and aborts when the anchor is missing or not unique, before writing anything.

重复执行不会造成二次改写：已应用的编辑会被识别并跳过（输出 `already patched`）。唯一的例外是 `patch_mpu6050_i2c.py`——它的 probe 锚点已被第 6 个 ODR 脚本改写，因此在**已全部应用**的树上重跑会以 `expected 1 match, found 0` 退出，不改动任何文件。按上表顺序在 diag1 树上执行不受影响。实测：对最终树重跑整组脚本，树哈希不变。  
Re-running does not edit twice: applied edits are detected and skipped (`already patched`). The one exception is `patch_mpu6050_i2c.py` — the ODR script (step 6) rewrites its probe anchor, so on a **fully applied** tree it exits with `expected 1 match, found 0` without changing a file. Running in the order above on a diag1 tree is unaffected. Measured: re-running the whole set against the final tree leaves its hash unchanged.

`overlay/` 已经携带变换后的最终文件，`apply_overlay.py` 安装的就是它们；脚本用于复核改动内容，不是安装的前置步骤。  
`overlay/` already carries the final files and `apply_overlay.py` installs those; the scripts document what changed and are not a prerequisite.

新目标的板文件（`*.px4board`、两份 `nuttx-config/*/defconfig`、两份 ROMFS `rcS`）和 [bootloader-16mb](../bootloader-16mb/README.md) 工程是新增文件，不属于锚点变换，直接收录在 `overlay/` 与 `bootloader-16mb/`，哈希见 [SOURCE-SHA256SUMS](../SOURCE-SHA256SUMS)。另有一处对 diag1 文件的修改也没有锚点脚本：`overlay/boards/openbl/esp32s3/src/openbl_diag.c` 在 diag1 版本上增加 `heap` 子命令（内核/用户堆与 PSRAM 查询），最终文件以 overlay 为准。  
The new targets' board files (`*.px4board`, the two `nuttx-config/*/defconfig`, the two ROMFS `rcS`) and the [bootloader-16mb](../bootloader-16mb/README.md) project are new files carried verbatim in `overlay/` and `bootloader-16mb/`, not anchor transformations; their hashes are in [SOURCE-SHA256SUMS](../SOURCE-SHA256SUMS). One diag1 file is also edited without an anchor script: `overlay/boards/openbl/esp32s3/src/openbl_diag.c` adds a `heap` subcommand (kernel/user heap and PSRAM queries) on top of the diag1 file; the overlay copy is the final version.

| 顺序<br>Order | 脚本<br>Script | 作用<br>Effect |
|---|---|---|
| 1 | `patch_config_names.py` | 把 fork 中 `^openbl_esp32s3_(diag\|gcs)$` 放行为含 `sensors` 的 6 处构建判断（版本头、px4_git、nuttx 初始化、ROMFS 生成、镜像输出目标）。<br>Widens the fork's `^openbl_esp32s3_(diag\|gcs)$` checks in six build files to include `sensors` (version header, `px4_git`, NuttX init, ROMFS generation, image output target). |
| 2 | `patch_boardh_allow_i2c_reset.py` | 从 `include/board.h` 的诊断档守卫中移除 `CONFIG_I2C_RESET`，使总线恢复功能可用；`CONFIG_I2C_DRIVER` 仍被禁止。<br>Removes `CONFIG_I2C_RESET` from the diagnostic-profile guard in `include/board.h`; `CONFIG_I2C_DRIVER` stays forbidden. |
| 3 | `patch_mpu9250_i2c_nospi.py` | 无 `CONFIG_SPI` 时让 I²C 驱动用 `uint32_t` DRDY 字段、DRDY 中断路径直接返回 false，并且不注册 SPI 变体模块。<br>Without `CONFIG_SPI`, the I²C driver uses a `uint32_t` DRDY field, its DRDY interrupt path returns false, and the SPI variant is not registered. |
| 4 | `patch_mpu6050_i2c.py` | 同一驱动兼容 MPU-60X0 类芯片（`WHO_AM_I` 0x68）：接受 0x68、复位值 0x40、跳过不存在的 `ACCEL_CONFIG2`、使用 340 LSB/°C 温度换算；真 9250（0x71）行为不变。<br>Makes the driver accept MPU-60X0-class parts (`WHO_AM_I` 0x68): accepts 0x68 and reset value 0x40, skips the absent `ACCEL_CONFIG2`, uses the 340 LSB/°C temperature scale; a real 9250 (0x71) keeps upstream behaviour. |
| 5 | `patch_driver_device_dep.py` | 给 `mpu9250`、`bmp280`、`spl06` 的 CMake 增加 `drivers__device` 依赖；最小目标里没有别的模块替它们带入 `device::I2C`。<br>Adds the `drivers__device` dependency to `mpu9250`, `bmp280` and `spl06`; the minimal target has no other module that pulls in `device::I2C`. |
| 6 | `patch_mpu6050_odr.py` | 仅对 0x68 芯片写 `SMPLRT_DIV=1`（500 Hz）并把采样间隔、FIFO 打包与时间戳一律改用 2000 µs；9250 仍为 1 kHz。<br>For 0x68 parts only, writes `SMPLRT_DIV=1` (500 Hz) and uses a 2000 µs period for sampling, FIFO batching and timestamps; the 9250 stays at 1 kHz. |

用法 / Usage（在固定导出树上逐个执行，顺序如上 / run in this order on the pinned export）：

```sh
python3 patches/patch_config_names.py            /path/to/PX4-Autopilot
python3 patches/patch_boardh_allow_i2c_reset.py  /path/to/PX4-Autopilot
python3 patches/patch_mpu9250_i2c_nospi.py       /path/to/PX4-Autopilot
python3 patches/patch_mpu6050_i2c.py             /path/to/PX4-Autopilot
python3 patches/patch_driver_device_dep.py       /path/to/PX4-Autopilot
python3 patches/patch_mpu6050_odr.py             /path/to/PX4-Autopilot
```

这些脚本对 fork 原始文本做精确匹配，因此只在 `090e22da` 的固定导出上可复现；换了上游小版本会被拒绝而不是静默改错。  
The scripts match the fork's original text exactly, so they reproduce only on the pinned `090e22da` export; a different upstream revision is rejected rather than silently mis-edited.
