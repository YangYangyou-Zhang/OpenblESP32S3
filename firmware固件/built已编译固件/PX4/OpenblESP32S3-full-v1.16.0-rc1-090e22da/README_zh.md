# OpenblESP32S3 full · USB 与 WiFi MAVLink 全功能台架固件

[English](README.md)

ESP32-S3-WROOM-1 N16R8 台架版，把 sensors 与 dual02 两条线的功能合到一个应用：sensors/EKF2、混控与控制链、8 路有刷 PWM、GPIO2 电池电压、两路 I2C（含磁罗盘）探测、WiFi AP/STA 与手动凭据编辑、USB 与 WiFi 双 MAVLink、LittleFS 参数持久化、完整 1420 项已使用参数。USB 只传输 MAVLink，不保留常驻启动日志控制台；需要时从 QGC 的 MAVLink Console 临时打开。**这是台架测试固件：未试飞，未解锁，未驱动执行器。**

## 连接 QGroundControl

1. **USB**　在 **Comm Links** 新建 **Serial**，选择本板串口（台架为 `COM68`）。USB 直接传输 MAVLink；没有开机日志流。
2. **WiFi AP**　连接无线 `openblesp32s3`，口令 `12345678`（编译默认，`WIFI_AP_AUTO=1` 开机自启）。AP 地址 `172.29.247.1/24`，首个客户端取得 `172.29.247.2`；板端 UDP `14556`，QGC 监听 UDP `14550`。AP 模式使用固定对端 `172.29.247.2`。USB 与 WiFi 可同时在线。
3. **Console**　在 **分析工具 → MAVLink Console** 中按需打开，两条链路都可使用。关闭会话即释放；正常应用运行期间无常驻原始控制台。

## 参数与凭据

参数总表 1420 项（已使用；元数据 1441 项）。USB 与 WiFi 分别完整读取并核对名称-索引一致。

| 参数 | 含义 | 编译/台架值 |
|---|---|---|
| `WIFI_MODE` | `0` 关闭、`1` STA、`2` AP；编译默认 `0`，`WIFI_AP_AUTO=1` 时开机置 `2` | 台架读回 `2` |
| `WIFI_AP_AUTO` | `1` 开机自动启动 AP；编译默认 `1` | `1` |
| `WIFI_LPORT` | 板端本地 UDP 端口 | `14556` |
| `WIFI_RPORT` | 地面站监听的 UDP 端口 | `14550` |
| `WIFI_IP0`…`WIFI_IP3` | 对端 IPv4 四段；STA 全零为广播发现；AP 使用首个 DHCP 租约 | `0.0.0.0` |

手动编辑：在 Console 运行 `openbl_wifi config`，选择 `AP` 或 `STA`，按提示输入 SSID 与口令（留空保留原值，非空只替换该项），输入 `SAVE` 确认，约一秒后应用。凭据以明文保存在板载 Flash，不在日志中回显。使用可信链路，不要提交真实 STA 凭据或带凭据的截图。出厂 AP 的 SSID 和口令是公开台架默认值，可覆盖。

## 镜像与烧录

只更新与现有 16 MB 引导和分区表匹配的 N16R8 整机。应用写入 `0x10000`，长度 1,827,216 字节（结束于 `0x1ce190`，不含）。分区表自 `0x8000` 起，其前 3,072 字节的 SHA-256 为 `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691`。本轮写入后全量回读，引导/NVS/PHY、参数卷和 WiFi 凭据槽的摘要均未改变。[刷写记录](evidence/FLASH-APP.json)

应用 SHA-256：`492f3faf71e5f60e2d85cd8b3b7f12f96971b278ad4ac84670ab1ab26d414d47`。用 USB-JTAG 刷完后必须断电重启一次，应用才会启动（已多次实测）。

[应用镜像](openbl_esp32s3_full.bin) · [校验清单](SHA256SUMS) · [有效源码、最终配置和构建依赖](../../../src编译源代码资料/PX4/full/README_zh.md)

## 2026-12-01 实板结果

12 秒接收窗口，两链路分时读取全表并同时接收遥测。电压为台架电源读数，未校准。

| 链路 | 完整参数 | 心跳 | 姿态 | 电池状态 | 末次电压 | 未解锁 | 姿态有效 |
|---|---:|---:|---:|---:|---:|---|---|
| USB | 1420 | 19 | 238 | 10 | 22.286 V | 是 | 是 |
| WiFi AP | 1420 | 10 | 132 | 6 | 22.286 V | 是 | 是 |

- USB Console 连续两次重新打开均为 6.58 秒，板内保留 1 个 `mavlink_shell`；60 项参数逐项读取 60/60 应答。IMU 状态为 `FIFO overflow: 0 events`，`commander status` 为 Disarmed，`ekf2 status` 为 `attitude: 1`。[USB 记录](evidence/USB-CONSOLE-SESSIONS.json) · [参数读取记录](evidence/USB-PARAM-READS.json)
- 手动保存 AP 凭据（公开出厂值）后 AP 恢复；`WIFI_AP_AUTO` 在 0/1 间可写。双链路均通过凭据输入私密性探针。[双链路记录](evidence/DUAL-LINK-01.json)
- 三次软件复位：AP 自启恢复；复位后 WiFi 完整读取 1420 参数并收到姿态/电池遥测；`WIFI_AP_AUTO=0` 跨复位保留，恢复 `1` 后 AP 回归，STA 凭据记录完整。[复位记录](evidence/REBOOT-PERSISTENCE.json)
- 抓取窗口 `top` 显示约 94.6% 时间在任务、3.85% 空闲；内部堆空闲 32.8 KiB。该满栈台架版没有可承诺的飞行 CPU 余量。

## 限制与未验证

- 未试飞、未解锁、未驱动执行器；混控、控制器和 PWM 只验证了初始化与未解锁状态。
- 电池电压来自 GPIO2 ADC，未标定；不提供电流与剩余电量。
- 本板台架只装了板载 IMU；两路 I2C 的气压计与磁罗盘驱动都已编入并探测，但无对应硬件可确认检测结果。
- STA 模式与手动编辑器已编入，保存路径已验证；本次验收走 AP，保存的 STA 网络在此台架不可达。
- 未逐项操作桌面 QGC 图形界面（使用自动化客户端验证 QGC 所用协议）；未做物理断电冷启、长期运行及双链路同时满速下载。
- AP 模式按单客户端设计，固定对端为首个 DHCP 租约 `172.29.247.2`。
- 极端情况下，如果主机在 WiFi 全表传输中途停止读取 UDP 十余秒再恢复，板端 WiFi UDP 实例可能持续报发送错误；把 `WIFI_MODE` 切到 `0` 再回 `2`（或重启）可恢复。持续读取的 QGC 式客户端未复现。
