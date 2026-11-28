#!/usr/bin/env python3
"""Bridge the ESP32-S3 USB CDC to UDP so QGroundControl can connect over UDP.

Why: QGC's USB serial link drives the CDC DTR/RTS lines in a way that this
board's USB-Serial/JTAG block treats as a reset (RTS is the EN line); the
vehicle then sits in reset while QGC keeps sending parameter requests into a
silent port.  This bridge opens the port with both lines released (same as
tools/esp_open.py) and forwards MAVLink both ways over UDP.

Model: QGC "UDP" link listens on port 14550 (its default).  The vehicle
pushes MAVLink to that port; QGC learns the sender's address from the packet
and answers there.  The bridge therefore:
  - forwards everything from the serial port to 127.0.0.1:14550 (and to the
    last learned QGC address),
  - forwards anything received on its own UDP socket to the serial port,
  - reopens the serial port if the board resets and the handle goes away.

Usage:
    python mavlink_udp_bridge.py [COM68] [--gcs-port 14550]

In QGC: Application Settings -> Comm Links -> Add: Type UDP, Port 14550
(add the same port as above), Connect.  Do NOT also enable the USB/COM68 link.
"""
import argparse
import socket
import sys
import time

import serial

TS = lambda: time.strftime("%H:%M:%S")


def open_port(port):
    ser = serial.Serial()
    ser.port = port
    ser.baudrate = 115200
    ser.timeout = 0.05
    ser.write_timeout = 2.0
    ser.open()
    ser.dtr = False   # DTR = GPIO0 (boot strap) on this board
    ser.rts = False   # RTS = EN (reset) on this board
    return ser


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("port", nargs="?", default="COM68")
    ap.add_argument("--gcs-port", type=int, default=14550)
    ap.add_argument("--gcs-host", default="127.0.0.1")
    args = ap.parse_args()
    gcs_target = (args.gcs_host, args.gcs_port)

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("127.0.0.1", 0))
    sock.setblocking(False)
    print(f"{TS()} local udp {sock.getsockname()[0]}:{sock.getsockname()[1]} -> gcs {gcs_target}", flush=True)

    ser = None
    peer = None
    to_udp = to_ser = 0
    last_stats = time.time()

    while True:
        if ser is None:
            try:
                ser = open_port(args.port)
                print(f"{TS()} {args.port} opened (dtr=0 rts=0)", flush=True)
            except Exception as exc:  # noqa: BLE001
                print(f"{TS()} open {args.port} failed: {exc}", flush=True)
                time.sleep(1.0)
                continue

        try:
            data = ser.read(ser.in_waiting or 1)
        except Exception as exc:  # noqa: BLE001
            print(f"{TS()} serial read failed ({exc}); reopening", flush=True)
            try:
                ser.close()
            except Exception:  # noqa: BLE001
                pass
            ser = None
            time.sleep(0.5)
            continue

        if data:
            to_udp += len(data)
            for dst in ({gcs_target, peer} if peer else {gcs_target}):
                try:
                    sock.sendto(data, dst)
                except OSError:
                    pass

        try:
            pkt, addr = sock.recvfrom(4096)
        except (BlockingIOError, OSError):
            pkt, addr = None, None

        if pkt:
            if peer != addr:
                print(f"{TS()} gcs replies from {addr[0]}:{addr[1]}", flush=True)
                peer = addr
            to_ser += len(pkt)
            try:
                ser.write(pkt)
            except Exception as exc:  # noqa: BLE001
                # Do NOT reopen here: opening this USB-JTAG CDC resets the chip,
                # so a reopen loop turns a transient write timeout into a reset
                # loop.  Drop the packet and keep the handle.
                print(f"{TS()} serial write failed ({exc}); packet dropped", flush=True)
                time.sleep(0.05)

        if time.time() - last_stats >= 10:
            print(f"{TS()} serial->udp {to_udp} B, udp->serial {to_ser} B, peer {peer}", flush=True)
            last_stats = time.time()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(0)
