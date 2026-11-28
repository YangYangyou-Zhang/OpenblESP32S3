# OpenblESP32S3：电机为什么只能怠速 / Why the motors stayed at idle

**`spoolfix1` 修的是 `Copter::takeoff_check()` 的条件编译，不是陀螺仪、PID、四轴混控矩阵或 PWM 引脚。** 当前台架包是 [ArduCopter 4.7.3 · spoolfix1](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md)，另有[已修复的 4.7.0-beta7](../../built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md)。两个包均已编译并校验，未上板或试飞。项目保留修复前的测试和反汇编结论，不提供可误刷的未修复包。  
**`spoolfix1` fixes the compile-time guard around `Copter::takeoff_check()`, not the gyro, PID gains, quad mixer or PWM pins.** The current bench package is [ArduCopter 4.7.3 spoolfix1](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md); the [patched 4.7.0-beta7](../../built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/README.md) is also available. Both builds have been compiled and verified, not flashed or flown. Before-fix test results and disassembly findings are retained; no unpatched package is distributed.

## 故障链路 / What happened

1. **现象：** 地面站里的姿态随板子变化，电机也会启动，但推杆只有怠速和启动过程中的低速变化，不能连续调速；横滚、俯仰也不产生可见的四路差动。这不是“油门正常，只有混控坏了”。  
   **Symptom:** The displayed attitude followed the board and the motors started, but throttle produced only the low-speed idle transition, not proportional speed. Roll and pitch produced no apparent motor differential. Normal collective throttle was **not** working either.
2. **为什么卡住：** 在自稳模式中，非零油门请求升速。[电机状态机](https://github.com/ArduPilot/ardupilot/blob/d9c5097c3d8333435712ffed86bca8ce00c4bb46/libraries/AP_Motors/AP_MotorsMulticopter.cpp#L705-L740)完成怠速爬升后设置 `spoolup_block=true`，等待起飞检查清除它。本板没有 ESC 遥测，原[起飞检查函数](https://github.com/ArduPilot/ardupilot/blob/d9c5097c3d8333435712ffed86bca8ce00c4bb46/ArduCopter/takeoff_check.cpp#L7-L54)的**整个函数体**却都在 `#if HAL_WITH_ESC_TELEM && FRAME_CONFIG != HELI_FRAME` 里面，编译后直接返回。故障 beta7 的 ELF 和应用镜像中，该函数只有 `entry` 和 `retw.n`，共 5 字节。  
   **Why it stuck:** In Stabilize, nonzero throttle requests spool-up. After the idle ramp the [motor state machine](https://github.com/ArduPilot/ardupilot/blob/d9c5097c3d8333435712ffed86bca8ce00c4bb46/libraries/AP_Motors/AP_MotorsMulticopter.cpp#L705-L740) sets `spoolup_block=true` and waits for the takeoff check to clear it. This board has no ESC telemetry, but the **entire body** of the [original check](https://github.com/ArduPilot/ardupilot/blob/d9c5097c3d8333435712ffed86bca8ce00c4bb46/ArduCopter/takeoff_check.cpp#L7-L54) was inside `#if HAL_WITH_ESC_TELEM && FRAME_CONFIG != HELI_FRAME`. In the failing beta7 ELF and flash image the function was just `entry` and `retw.n`: five bytes that returned immediately.
3. **为什么像是没有混控：** 状态一直是 `GROUND_IDLE`。[自稳模式](https://github.com/ArduPilot/ardupilot/blob/d9c5097c3d8333435712ffed86bca8ce00c4bb46/ArduCopter/mode_stabilize.cpp#L19-L48)此时把期望油门置零；[电机输出](https://github.com/ArduPilot/ardupilot/blob/d9c5097c3d8333435712ffed86bca8ce00c4bb46/libraries/AP_Motors/AP_MotorsMatrix.cpp#L143-L181)给每个启用的电机同一个怠速目标，不使用各电机的混控结果。**不是把电机永久绑到了同一个 PWM 通道。** 这两个文件用于解释现象，没有被本补丁修改。  
   **Why it looked like a mixer failure:** In `GROUND_IDLE`, [Stabilize](https://github.com/ArduPilot/ardupilot/blob/d9c5097c3d8333435712ffed86bca8ce00c4bb46/ArduCopter/mode_stabilize.cpp#L19-L48) sets desired throttle to zero. [Motor output](https://github.com/ArduPilot/ardupilot/blob/d9c5097c3d8333435712ffed86bca8ce00c4bb46/libraries/AP_Motors/AP_MotorsMatrix.cpp#L143-L181) gives every enabled motor the same idle target instead of applying per-motor thrust requests. **The PWM channels are not tied together.** These two files explain the behavior; this fix did not change them.

## 具体改了哪里 / What changed

| 补丁与代码位置<br>Patch and code location | 改动和边界<br>Change and scope |
|---|---|
| **[0001：本次怠速修复](patches/0001-Copter-clear-spoolup-block-without-esc-telem.patch)** — `ArduCopter/takeoff_check.cpp`，`Copter::takeoff_check()`<br>**Ground-idle fix** | 外层条件改为仅排除直升机；只把 ESC 告警计时和 `motors_takeoff_check()` 转速检查留在 `HAL_WITH_ESC_TELEM` 内。无遥测时仅将 **ESC 这一项**视为不适用，地面仍按 `motor_check_passed && load_adequate` 放行；不是无条件清锁。<br>The outer guard now excludes only helicopters. Only the ESC warning timer and RPM check need telemetry. Without it, **only the ESC-specific test** is inapplicable; on the ground the block still clears only when `motor_check_passed && load_adequate`. |
| **[0002：原板已有的有刷默认值](patches/0002-Motors-preserve-board-brushed-default.patch)** — `libraries/AP_Motors/AP_MotorsMulticopter.cpp`，`PWM_TYPE` 参数声明<br>**Existing brushed startup default** | 本板用 `AP_MOTORS_PWM_TYPE_DEFAULT=3` 提供 `MOT_PWM_TYPE` 的编译默认值，避免首次无已保存参数时，输出初始化早于默认参数重载而选成普通舵机 PWM。其他板仍默认 `NORMAL`。它处理输出模式选择，**不能修复起飞检查**，也不强制覆盖已保存的模式。<br>This board supplies a compiled brushed default (`3`) so first-boot output initialization need not wait for defaults to reload. Other boards retain `NORMAL`. It selects the output mode; **it cannot fix the takeoff check** and does not force a saved parameter to change. |
| **[0003：仅构建工具](patches/0003-Waf-build-from-exported-revision.patch)** — `Tools/ardupilotwaf/git_submodule.py`，`_git_head_hash()`<br>**Build tooling only** | 无 Git 的源码导出从经校验的 `.git-revision` 读取版本。此改动不在飞控运行，不修改电机、保护或参数。<br>A Git-free source export reads its verified revision from `.git-revision`. This change runs on the build host, not the flight controller. |

对有 ESC 遥测的四轴，原有转速检查仍然有效；对所有非直升机构建，若 HAL 能提供 CPU 负载，原条件 `平均 > 95%` 或 `峰值 > 99.5%` 仍阻止地面放行。直升机维持原路径。没有修改解锁、急停、失控保护或原板的 `ARMING_SKIPCHK` 设置。  
Telemetry-equipped multicopters retain their RPM checks. When the HAL provides CPU load, the original thresholds (average above 95% or peak above 99.5%) still block release on the ground. The helicopter path is unchanged. The patch does not alter arming, emergency stop, failsafes or the board’s `ARMING_SKIPCHK` setting.

## 验证与复现 / Evidence and reproduction

4.7.3 和 beta7 的相关上游起飞检查逻辑相同，两者均用[本机测试脚本](tests/run_takeoff_tests.py)编译真实的 `takeoff_check.cpp` 做修复前后对比。[4.7.3 回归记录](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/regression-results.txt) · [beta7 回归记录](tests/spoolfix1-results.txt)。  
Both releases had the same upstream takeoff-check logic. The [host test runner](tests/run_takeoff_tests.py) compiles the real `takeoff_check.cpp` for before-and-after comparison. [4.7.3 results](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/regression-results.txt) · [beta7 results](tests/spoolfix1-results.txt).

| 配置<br>Configuration | 修复前通过项<br>Before | 修复后通过项<br>After |
|---|---:|---:|
| 本板：无 ESC 遥测四轴<br>This board: multicopter without ESC telemetry | 5/16 | 16/16 |
| 有 ESC 遥测四轴<br>Multicopter with ESC telemetry | 19/19 | 19/19 |
| 直升机，无 / 有遥测<br>Helicopter, without / with telemetry | 4/4、4/4 | 4/4、4/4 |

两份修复版最终 `.bin` 中的 `Copter::takeoff_check()` 均为 164 字节，并已分别与各自的 ELF 逐字节比对。见 [4.7.3 镜像验证](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/build-verification.json)。这是 43/43 项主机检查和镜像验证，**不是实机调速或试飞验证**。  
In both fixed flash images the function is 164 bytes and matches its own ELF byte for byte. See the [4.7.3 image verification](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/build-verification.json). These are 43/43 passing host checks and binary checks, **not motor or flight tests on hardware**.

复现构建使用[板定义及默认参数](esp32s3Openbl/)和[构建脚本](build_spoolfix1.sh)。按上述顺序应用补丁（上游 Git 工作副本不需要 0003），再把**对应版本**的覆盖文件作为 `openbl/spoolfix1-extra-hwdef.dat` 传入：[4.7.3](releases/4.7.3/spoolfix1-extra-hwdef.dat) / [beta7](spoolfix1-extra-hwdef.dat)。4.7.3 的完整提交和工具链见[构建记录](releases/4.7.3/README.md)。  
Use the [board definition and defaults](esp32s3Openbl/) and [build script](build_spoolfix1.sh). Apply the patches above in order (0003 is unnecessary in an upstream Git checkout), then supply the matching version overlay at `openbl/spoolfix1-extra-hwdef.dat`: [4.7.3](releases/4.7.3/spoolfix1-extra-hwdef.dat) / [beta7](spoolfix1-extra-hwdef.dat). See the [build record](releases/4.7.3/README.md) for the full 4.7.3 commit and toolchain.

首次台架验证请拆桨、断开电机动力，仅给飞控供电；先确认 `RC_CHANNELS` 油门输入连续变化，再按正常 `STABILIZE` 和正常解锁流程看 `SERVO_OUTPUT_RAW` 是否越过怠速并产生横滚/俯仰差动。它是软件输出命令，不是电机转速；接电机前还须测引脚波形、停机及所配置的失控响应。电机测试页不走这条正常控制链。  
For first bench checks, remove props and disconnect motor power. Confirm continuous throttle in `RC_CHANNELS`, then check `SERVO_OUTPUT_RAW` in normally armed Stabilize for throttle above idle and differential roll/pitch commands. These are software commands, not motor RPM. Scope the outputs and verify disarm and configured failsafe behavior before connecting motors; the motor-test page does not use this control path.
