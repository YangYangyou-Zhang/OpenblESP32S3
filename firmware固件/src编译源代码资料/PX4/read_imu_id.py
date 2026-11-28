#!/usr/bin/env python3
"""Read the Openbl IMU WHO_AM_I through a disarmed ArduCopter MAVLink 2 link.
No port scanning, arming, parameter changes or register writes. Bench use only.
"""
import argparse
import os
from pathlib import Path
import re
import secrets
import time


def receive(link, messages, deadline):
    left = deadline - time.monotonic()
    if left <= 0:
        raise TimeoutError('No matching reply before timeout; check the selected port and MAVLink 2.')
    msg = link.recv_match(type=messages, blocking=True, timeout=left)
    if msg is None:
        raise TimeoutError('No matching reply before timeout; check the selected port and MAVLink 2.')
    return msg


def read_id(link, mav, timeout):
    deadline = time.monotonic() + timeout
    while True:
        hb = receive(link, 'HEARTBEAT', deadline)
        if hb.autopilot == mav.MAV_AUTOPILOT_ARDUPILOTMEGA and hb.get_srcComponent() == mav.MAV_COMP_ID_AUTOPILOT1:
            break
    if hb.base_mode & mav.MAV_MODE_FLAG_SAFETY_ARMED:
        raise RuntimeError('Refusing to probe an armed aircraft. Disconnect motor power for bench use.')
    if hb.get_msgbuf()[0] != 0xFD:
        raise RuntimeError('Device operations require MAVLink 2; the flight-controller heartbeat is MAVLink 1.')
    target = (hb.get_srcSystem(), hb.get_srcComponent())
    req = secrets.randbits(32)
    link.mav.device_op_read_send(*target, req, mav.DEVICE_OP_BUSTYPE_I2C, 0, 0x68, b'', 0x75, 1, 0)
    deadline = time.monotonic() + timeout
    while True:
        msg = receive(link, ['DEVICE_OP_READ_REPLY', 'HEARTBEAT'], deadline)
        if (msg.get_srcSystem(), msg.get_srcComponent()) != target:
            continue
        if msg.get_type() == 'HEARTBEAT':
            if msg.base_mode & mav.MAV_MODE_FLAG_SAFETY_ARMED:
                raise RuntimeError('Vehicle armed while waiting; stopping the probe.')
            continue
        if msg.request_id != req:
            continue
        if msg.result != 0 or msg.regstart != 0x75 or msg.count != 1 or msg.bank != 0:
            raise RuntimeError(f'Invalid device reply: result={msg.result}, reg={msg.regstart:#x}, count={msg.count}, bank={msg.bank}')
        return int(msg.data[0])


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--port', required=True, help='Explicit hardware serial port, e.g. COM7 or /dev/ttyACM0')
    ap.add_argument('--baud', type=int, default=115200)
    args = ap.parse_args()
    if not (re.fullmatch(r'COM[1-9][0-9]*', args.port, re.I) or args.port.startswith('/dev/') and Path(args.port).is_char_device()):
        ap.error('Use a physical serial port only (no network endpoints or files).')
    if args.baud <= 0:
        ap.error('Baud rate must be positive.')
    os.environ['MAVLINK20'] = '1'
    from pymavlink import mavutil
    from pymavlink.dialects.v20 import ardupilotmega as mav
    mavutil.set_dialect('ardupilotmega')
    link = mavutil.mavserial(args.port, baud=args.baud, autoreconnect=False)
    try:
        value = read_id(link, mav, timeout=6)
        print(f'I2C0, address=0x68, reg=0x75, WHO_AM_I=0x{value:02X}')
        if value in (0x00, 0xff):
            raise RuntimeError('Not a valid ID for the expected IMUs; check power, wiring and pull-ups.')
    finally:
        link.close()


if __name__ == '__main__':
    try:
        main()
    except (ImportError, OSError, RuntimeError, TimeoutError) as exc:
        raise SystemExit(str(exc)) from exc
