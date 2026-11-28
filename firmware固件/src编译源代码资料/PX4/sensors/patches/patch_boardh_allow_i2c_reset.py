#!/usr/bin/env python3
"""Allow CONFIG_I2C_RESET on this board (keep CONFIG_I2C_DRIVER forbidden).

A slave that is mid-transfer when the MCU resets (the native USB-CDC close
resets the ESP32-S3) keeps SDA low and wedges the bus; the next boot's driver
probe then fails.  With CONFIG_I2C_RESET the NuttX ESP32-S3 I2C driver
provides .reset (9 clock pulses) and PX4's device::I2C calls I2C_RESET after a
failed transfer, which lets the probe recover without a power cycle.

CONFIG_I2C_RESET is a software recovery feature of the I2C controller, not an
extra peripheral, so it is taken out of the bench-profile guard.

Usage: patch_boardh_allow_i2c_reset.py <px4-root>
"""
import sys
from pathlib import Path

REL = "boards/openbl/esp32s3/nuttx-config/include/board.h"

OLD = """    defined(CONFIG_ESP32S3_UART1) || defined(CONFIG_ESP32S3_UART2) || defined(CONFIG_ESP32S3_I2C1) || \\
    defined(CONFIG_I2C_DRIVER) || defined(CONFIG_I2C_RESET)
"""

NEW = """    defined(CONFIG_ESP32S3_UART1) || defined(CONFIG_ESP32S3_UART2) || defined(CONFIG_ESP32S3_I2C1) || \\
    defined(CONFIG_I2C_DRIVER)
"""


def main():
    p = Path(sys.argv[1]) / REL
    text = p.read_text(encoding="utf-8")

    if text.count(OLD) == 1:
        p.write_text(text.replace(OLD, NEW), encoding="utf-8")
        print("changed:", REL)
        return

    if "defined(CONFIG_I2C_DRIVER) || defined(CONFIG_I2C_RESET)" not in text:
        print("already patched:", REL)
        return

    raise SystemExit(f"{REL}: guard block not in the expected form")


if __name__ == "__main__":
    main()
