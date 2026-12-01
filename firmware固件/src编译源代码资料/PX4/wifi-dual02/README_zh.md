# dual02 有效源码与构建配置

[English](README.md) · [对应固件与实板记录](../../../built已编译固件/PX4/OpenblESP32S3-wifi-dual02/README_zh.md)

该归档保存 **56 份构建锁指定的最终文件**、2 份生成配置与原始锁。应用 SHA-256 为 `7fb2305e4aa080a3fee6ab9d4453f95a4f152d4083c590df53825a1fff9c68d6`。

| 文件 | 用途 |
|---|---|
| [overlay](overlay/) | 保留 PX4 根目录下的相对路径。包含板级初始化、ROMFS 启动脚本、WiFi 与电池模块、USB 驱动、NuttX 和 MAVLink Console 相关代码。 |
| [standalone.lock.json](standalone.lock.json) | 上游版本、组件和文件哈希。将 `source_sha256` 的 10 项与 `standalone_sha256` 的 51 项合并，5 个同名项取后者，得到最终 56 项。 |
| [config/boardconfig](config/boardconfig) · [config/nuttx.config](config/nuttx.config) | 本次构建实际生成的 PX4 与 NuttX 配置。后者在原构建树中为 `out/NuttX/nuttx/.config`。 |
| [SOURCE-SHA256SUMS](SOURCE-SHA256SUMS) | 从此目录执行 `sha256sum -c SOURCE-SHA256SUMS` 可核验以上 59 个文件。 |

## 运行相关改动

- **启动与 Console**　`openbl_boot_main` 执行 NSH 初始化并返回。启动脚本先建立 USB MAVLink，再启动 WiFi 和传感器；应用使用 `SYSLOG_NONE` 和空标准流。MAVLink 在请求到来时通过管道创建临时 shell。[板级入口](overlay/boards/openbl/esp32s3/src/init.c) · [rcS](overlay/ROMFS/openbl_esp32s3_wifi/init.d/rcS) · [临时 shell](overlay/src/modules/mavlink/mavlink_shell.cpp)
- **USB 修复**　保留了 debug05 中对 USB Serial/JTAG 在双核下收发及中断路径的同步保护。该修正使驱动对共享缓冲区的访问遵循同一临界区。[驱动源码](overlay/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/esp32s3/esp32s3_usbserial.c)
- **WiFi 设置**　七个数字参数控制模式、端口和对端地址。交互流程单独处理 STA/AP 的 SSID 和口令。板上保存的 `WIFI_MODE=1` 与 `IMU_INTEG_RATE=125` 属于本次台架设置，这两个参数的编译默认值分别为 `0` 和 `200`。[参数定义](overlay/boards/openbl/esp32s3/src/openbl_wifi_params.c) · [交互入口](overlay/boards/openbl/esp32s3/src/openbl_wifi.cpp)

## 构建范围

实际构建使用 PX4 `090e22da`、NuttX `75819a38`、apps `8ff533be`、HAL `65d20bfe`、Xtensa GCC 13.2.0 和 esptool 4.12.0。USB 角色为 `OPENBL_USB_ROLE=mavlink-noconsole`，可保存凭据为 `OPENBL_WIFI_PROVISIONING=1`。CMake 的板级配置为 `openbl_esp32s3_wifi`，构建类型为 `MinSizeRel`，Ninja 目标 `openbl_wifi_bin` 采用单作业编译。

从零重建还需完整的固定版 PX4 及其嵌套源树、NuttX 树索引、HAL 源码与组件对象库、13 个 ESP32-S3 静态库、6 个 mbedTLS 补丁以及 LittleFS v2.5.1。该 LittleFS 源压缩包的 SHA-256 为 `77acdd699fbc8c62efe1467a90de4bde133517fb370b10a538e25d341a11b4e1`。本次交付核验了归档源码、实际配置与已构建镜像。从零编译需要另行准备上述依赖。
