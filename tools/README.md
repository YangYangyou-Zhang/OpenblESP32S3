# 台架工具 / Bench tools

## `mavlink_udp_bridge.py` — USB CDC ↔ UDP 转发（给 QGC 用）

**为什么需要它：** 本板的 USB-Serial/JTAG CDC 把 DTR 接到 GPIO0（BOOT）、RTS 接到 EN（复位）。QGC 直接打开 COM 口会拉动这两根线，芯片复位或停在下载模式，地面站只能看到一条“没有心跳”的串口。桥接工具以**释放 DTR/RTS** 的方式打开串口，再把 MAVLink 双向转成 UDP，QGC 用 UDP 链路连接即可。

**Why:** on this board the USB-Serial/JTAG CDC wires DTR to GPIO0 (BOOT) and RTS to EN (reset). QGC opening the COM port drives those lines, resetting the chip or holding it in download mode, and the ground station sees a serial port with no heartbeat. The bridge opens the port with DTR/RTS released and forwards MAVLink both ways over UDP; QGC connects through a UDP link instead.

### 运行 / Run

```sh
pip install pyserial pymavlink
python tools/mavlink_udp_bridge.py COM68 --gcs-port 14550
```

- 第一个参数是 USB CDC 的串口号（不写默认 `COM68`）；`--gcs-port` 是 QGC 的 UDP 监听端口（默认 14550）。
- 板子推送到 `127.0.0.1:14550`，并记住 QGC 的来源地址回发；QGC 发往桥接端口的包也会写回串口。
- 串口写入失败只丢弃该包并打印提示，**不会重开串口**（重开等于复位芯片）；只有读失败（板子复位/枚举变化）才重开。
- 不要清空接收缓冲（Windows `PurgeComm(PURGE_RXCLEAR)` 会让这条 CDC 链路立刻静默）。

- The first argument is the USB CDC port (default `COM68`); `--gcs-port` is QGC's UDP listening port (default 14550).
- The board pushes to `127.0.0.1:14550`; the bridge learns QGC's address and answers there, and forwards QGC packets back to the serial port.
- A serial write failure only drops that packet and prints a notice — the port is **not reopened** (reopening resets the chip). Only a read failure reopens it.
- Do not purge the receive buffer (`PurgeComm(PURGE_RXCLEAR)` silences this CDC link immediately on Windows).

### QGC 设置 / QGC setup

1. Application Settings → Comm Links → Add：类型 **UDP**，端口 **14550**（与上面一致），连接。
2. **不要**同时启用 USB/COM 口的链路。

1. Application Settings → Comm Links → Add: type **UDP**, port **14550** (the same as above), connect.
2. Do **not** also enable a USB/COM link.

### 抓到的心跳多、姿态少？/ Only a few message types?

没有地面站心跳时 PX4 只发最小消息集（心跳、SYS_STATUS、SERVO_OUTPUT_RAW 等，约 150 B/s）。自建脚本要按 1–2 Hz 向桥接端口发 `HEARTBEAT`（sysid 255、compid 190），`ATTITUDE` 等全量流才会出现；QGC 会自动发。

Without a GCS heartbeat PX4 only sends a minimal set (heartbeat, SYS_STATUS, SERVO_OUTPUT_RAW, ~150 B/s). Custom scripts must send `HEARTBEAT` (sysid 255, compid 190) at 1-2 Hz to the bridge port to get the full streams; QGC does this itself.

## `esp_open.py` — 统一的串口打开方式

给其它诊断脚本复用的打开函数：可选的 RTS/DTR 脉冲把芯片复位到应用（`reset=True`，默认）或以释放线的状态打开（`reset=False`）；统一不做接收缓冲清空。

A shared port-opening helper for the diagnostic scripts: an optional RTS/DTR pulse resets the chip into the application (`reset=True`, default) or opens with the lines released (`reset=False`); it never purges the receive buffer.
