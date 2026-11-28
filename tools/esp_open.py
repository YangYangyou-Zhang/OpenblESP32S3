#!/usr/bin/env python3
"""Open the ESP32-S3 USB-Serial/JTAG CDC port exactly like jtag_capture.py.

This exact sequence is the one that reliably leaves the chip running the
application (see the bring-up notes: the port must be opened with DTR/RTS at
their defaults, then pulsed).
"""
import time

import serial


def open_port(port, baud=115200, reset=True):
    ser = serial.Serial()
    ser.port = port
    ser.baudrate = baud
    ser.timeout = 0.2
    ser.write_timeout = 20.0
    ser.open()

    if reset:
        ser.rts = True
        ser.dtr = False
        time.sleep(0.2)
        ser.rts = False
        ser.dtr = True
        time.sleep(0.2)
        ser.rts = False
        ser.dtr = False
    else:
        ser.dtr = False
        ser.rts = False

    # Do NOT purge the receive pipe here: pyserial's reset_input_buffer() maps
    # to PurgeComm(PURGE_RXCLEAR) and reproducibly kills this CDC link (the host
    # then receives nothing while the device keeps running).
    return ser
