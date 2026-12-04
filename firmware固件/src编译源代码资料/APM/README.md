# ArduPilot 板级源码 / ArduPilot board files

板级目标为 `esp32s3Openbl`；镜像内报告板名 `OpenblESP32S3drone`。原始板定义与默认参数放在 [esp32s3Openbl/](esp32s3Openbl/)，对应 ArduPilot 源码树的 `libraries/AP_HAL_ESP32/hwdef/esp32s3Openbl/`。  
The build target is `esp32s3Openbl` and its embedded board name is `OpenblESP32S3drone`. The [board definition and defaults](esp32s3Openbl/) belong under `libraries/AP_HAL_ESP32/hwdef/esp32s3Openbl/` in the ArduPilot source tree.

## 正式版基线 / Stable source baseline

[ArduCopter 4.7.3 构建记录](releases/4.7.3/README.md) · [Openbl 定制固件与烧录清单](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md)。已核对嵌入版本、分区和怠速修复代码；43/43 项主机检查通过，未上板。  
[ArduCopter 4.7.3 build record](releases/4.7.3/README.md) · [Openbl firmware and flash layout](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/README.md). The embedded version, partitions and takeoff fix have been verified; 43/43 host checks passed. No board test has been performed.

## USB、WiFi、串口与传感器 / USB, WiFi, UARTs and sensors

`OpenblS3-USB-I2C-r3` 基于 4.7.3 spoolfix1，提供原生 USB MAVLink、WiFi UDP、三个硬件 UART 和 GPIO2 电压监测。r3 将 UART1 改为 TX `GPIO17`、RX `GPIO18`，与 PX4 full 的 GPIO 接线一致。两路气压计探测、I²C 罗盘和光流通过静态核验，r3 待实板验证。USB 和 WiFi 双链路的台架记录来自 r1。[r3 预览版下载与校验](../../built已编译固件/APM/ArduCopter-4.7.3-usb-i2c-r3/README.md) · [接口映射、校准、传感器与复现构建](releases/4.7.3/interfaces/README.md)

`OpenblS3-USB-I2C-r3` provides native USB MAVLink, WiFi UDP, three hardware UARTs and GPIO2 battery voltage monitoring on 4.7.3 spoolfix1. r3 sets UART1 to TX `GPIO17` and RX `GPIO18` to match PX4 full GPIO wiring. Both-bus barometer probing, I²C compasses and optical flow passed static checks and await r3 hardware testing. The USB and WiFi bench results come from r1. [r3 preview download and verification](../../built已编译固件/APM/ArduCopter-4.7.3-usb-i2c-r3/README.md) · [Interface mapping, calibration, sensors and build instructions](releases/4.7.3/interfaces/README.md)

## 怠速修复 / Ground-idle fix

4.7.3 和 beta7 都受同一问题影响：无 ESC 遥测时，`Copter::takeoff_check()` 被编译成空函数，不能清除电机升速阻塞。**0001 修正这个条件编译；0002 保留本板有刷 PWM 的首次启动默认值；0003 只影响 Waf 构建。** 见[故障链路、改动位置及两版验证结果](spoolfix1.md)。  
Both 4.7.3 and beta7 were affected: without ESC telemetry, `Copter::takeoff_check()` compiled to an empty function and could not release the spool-up block. **0001 fixes that compile guard; 0002 preserves the board’s brushed PWM startup default; 0003 affects only the Waf build.** See the [failure path, patch locations and verification of both versions](spoolfix1.md).

## 有刷电机默认值 / Brushed motor default

[原始改动记录](brushed-pwm-default-change.txt)涉及 `libraries/AP_Motors/AP_MotorsMulticopter.cpp`，并非只改板定义：当没有已保存参数时，电机输出初始化可能先于默认参数重新加载。该改动使 `PWM_TYPE` 的编译默认值接受板定义的 `AP_MOTORS_PWM_TYPE_DEFAULT=3`；其他板保留原来的 `PWMType::NORMAL`。  
The [original change note](brushed-pwm-default-change.txt) concerns `libraries/AP_Motors/AP_MotorsMulticopter.cpp`, not just the board files. On a first boot with no saved parameters, motor output initialization may run before parameter defaults reload. The change makes the compiled `PWM_TYPE` default honor the board's `AP_MOTORS_PWM_TYPE_DEFAULT=3` while retaining `PWMType::NORMAL` for other boards.

[默认参数](esp32s3Openbl/defaults.parm)是历史构建配置，不是实机调参包。其中 `ARMING_SKIPCHK` 不是 PX4 参数，也不应作为通用安全设置照搬。  
The [defaults](esp32s3Openbl/defaults.parm) are historical build settings, not a hardware-tested tuning profile. In particular, `ARMING_SKIPCHK` is not a PX4 parameter or a general-purpose safety setting.

烧录地址和分区以各修复版自己的清单为准：[4.7.3（当前台架版）](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/flasher_args.json) · [beta7（旧修复版）](../../built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/flasher_args.json)。未修复镜像不归档。  
Use each fixed build’s own flash manifest: [4.7.3 (current bench build)](../../built已编译固件/APM/ArduCopter-4.7.3-d9c5097c-spoolfix1/flasher_args.json) · [beta7 (older fixed build)](../../built已编译固件/APM/ArduCopter-4.7.0-beta7-97775f82-spoolfix1/flasher_args.json). Unpatched images are not archived.
