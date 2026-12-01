# OpenblESP32S3 dual02 · USB 与 WiFi MAVLink 台架固件

[English](README.md)

ESP32-S3-WROOM-1 N16R8 台架版通过 USB 和板载 WiFi 同时提供 MAVLink。两路均支持参数、姿态、电池电压及按需打开的 MAVLink Console。该配置用于台架，无 Commander、解锁、控制器、PWM 或执行器输出。

## 连接 QGroundControl

1. **USB**　在应用设置的 **Comm Links** 中添加 **Serial**，选择本板串口（测试机为 `COM68`）。USB 直接传输 MAVLink。若之前运行了串口转 UDP 的 Python 桥，先关闭它，让 QGC 独占串口。
2. **WiFi STA**　让地面站与板子在同一局域网，并让 QGC 监听 UDP `14550`。板端监听 `14556`。台架已保存的设置是 `WIFI_MODE=1` 和四段全零的对端地址，可通过广播发现。
3. **按需控制台**　在 **分析工具 → MAVLink Console** 中运行 `ver all`，可以看到版本时间 `Dec  1 2026 15:04:52`。正常应用运行期间 USB 和 UART0 均无常驻原始控制台。两次软件复位实测均在约 5.3 秒后收到首个有效 USB MAVLink 帧，此前有短暂引导输出。[启动观察](evidence/USB-BOOT-SIGNATURES-09.json)

## 参数与凭据

在 **参数（Parameters）** 中搜索 `WIFI_`。这些数字参数可从任一链路修改。最后一次改动后约一秒，应用会重新配置 WiFi。通过 WiFi 修改端口时，按新端口重连，也可在 USB 上继续操作。

| 参数 | 含义 | dual02 台架读回值 |
|---|---|---|
| `WIFI_MODE` | `0` 关闭、`1` STA、`2` AP；编译默认值是 `0` | `1` |
| `WIFI_LPORT` | 板子的本地 UDP 端口 | `14556` |
| `WIFI_RPORT` | 地面站监听的 UDP 端口 | `14550` |
| `WIFI_IP0`、`WIFI_IP1`、`WIFI_IP2`、`WIFI_IP3` | 地面站 IPv4 的四段，全零使用广播发现 | `0.0.0.0` |

首次配置 STA 时可先连接 USB。在 MAVLink Console 运行 `openbl_wifi config`，选择 `STA` 或 `AP`，在交互提示下输入 SSID 和口令，用 `SAVE` 确认。随后在参数表选择相应模式。有旧值时，每项留空保留原值，填入非空值只替换该项。需要再改时可重新执行同一命令。使用可信链路并关闭客户端本地回显及记录，输入内容经 MAVLink 传输且凭据以明文保存在板上 Flash。桌面 QGC 的本地输入历史尚未实测。

## 镜像与布局

只更新已有匹配引导和分区表的 16 MB N16R8。此包提供独立应用镜像，空片整机初始化需另行准备。应用写入起点 `0x10000`，镜像长 1,285,680 字节，结束地址 `0x149e30`（不含）。测试使用的分区表从 `0x8000` 起，其前 3,072 字节的 SHA-256 为 `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691`。实板全量回读匹配，写入前后核对了引导与分区表区域、参数卷及 WiFi 凭据槽。[应用镜像](openbl_esp32s3_wifi.bin) · [校验清单](SHA256SUMS) · [刷写记录](evidence/FLASH-APP-01.json)

应用 SHA-256 为 `7fb2305e4aa080a3fee6ab9d4453f95a4f152d4083c590df53825a1fff9c68d6`。[有效源码、最终配置和构建依赖](../../../src编译源代码资料/PX4/wifi-dual02/README_zh.md)

## 2026-12-01 实板结果

在同一个 **60.015 秒**主机接收窗口，板端保持未解锁 `STANDBY`，姿态值有效，电流与剩余电量均报告未知。表中数字是主机收到的消息数。参数读写按链路依次进行。[双链路记录](evidence/DUAL-MAVLINK-10.json)

| 链路 | 心跳 | 姿态 | 电池状态 | 末次电压 | 整次坏帧 | 完整枚举的已使用参数 |
|---|---:|---:|---:|---:|---:|---:|
| USB | 60 | 901 | 30 | 21.637 V | 0 | 231 |
| WiFi STA | 69 | 1048 | 35 | 21.637 V | 0 | 231 |

- 两路分别验证了 `WIFI_LPORT` 写入前读取、SET 应答和独立读回，各自的普通参数收帧序号为 `239 → 240 → 241`。两路 Console 都能释放并重新打开。[逐帧收据](evidence/DUAL-MAVLINK-10-RECEIPTS.json)
- 经 USB 将板端口 `14556` 改为 `14557` 后 WiFi 在新端口收到遥测，再经 WiFi 恢复为 `14556`。记录 04 的后续 USB 读参超时，整轮失败。记录 05 在新会话中从两端读回全部七项恢复值。[改值记录 04](evidence/CROSS-LINK-PORT-04.json) · [独立读回 05](evidence/CROSS-LINK-READBACK-05.json)
- 两端各执行一次留空 `SAVE`，STA 均重新就绪。另一次软件复位后，STA 自动重连，七项 WiFi 设置和台架保存的 `IMU_INTEG_RATE=125` 均能读回。复位后 30 秒评分窗口两路均零坏帧，USB 在该窗口前另有一帧解析异常。[重复保存](evidence/CREDENTIAL-BLANK-SAVE-06.json) · [软件复位](evidence/WARM-PERSISTENCE-07.json)
- 早期记录 01 在写入前出现一个 USB 坏帧，02 在 WiFi 同值操作阶段停止，具体子步骤未知，03 的 30 秒双链路检查通过。最终主机工具通过九组共 215 项回归。[01](evidence/DUAL-MAVLINK-01.json) · [02](evidence/DUAL-MAVLINK-02.json) · [03](evidence/DUAL-MAVLINK-03.json) · [主机回归](evidence/HOST-PARAM-RECEIPT-REGRESSION-03.log)

本轮使用自动化客户端在实板上验证 QGC 所用协议。桌面 QGC 操作、换用不同非空凭据、dual02 的 AP 与非零对端 IPv4、物理断电冷启、动作响应、电压标定及长期运行仍待实测。
