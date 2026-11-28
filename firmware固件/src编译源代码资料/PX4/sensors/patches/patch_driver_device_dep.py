#!/usr/bin/env python3
"""Link drivers__device into the sensor drivers used by the sensors target.

device::I2C::init()/transfer() live in src/lib/drivers/device/nuttx/I2C.cpp.
A flight build normally gets libdrivers__device.a pulled in by some other
module; this minimal target has nothing else, and the baro/IMU drivers do not
list it (ms5611 does, which is the convention followed here).

Usage: patch_driver_device_dep.py <px4-root>
"""
import sys
from pathlib import Path

EDITS = [
    ("src/drivers/barometer/bmp280/CMakeLists.txt",
     "\tDEPENDS\n\t\tpx4_work_queue\n\t)\n",
     "\tDEPENDS\n\t\tdrivers__device\n\t\tpx4_work_queue\n\t)\n"),
    ("src/drivers/barometer/goertek/spl06/CMakeLists.txt",
     "\tDEPENDS\n\t\tpx4_work_queue\n\t)\n",
     "\tDEPENDS\n\t\tdrivers__device\n\t\tpx4_work_queue\n\t)\n"),
    ("src/drivers/imu/invensense/mpu9250/CMakeLists.txt",
     "\tDEPENDS\n\t\tdrivers_accelerometer\n\t\tdrivers_gyroscope\n\t\tpx4_work_queue\n)\n",
     "\tDEPENDS\n\t\tdrivers_accelerometer\n\t\tdrivers_gyroscope\n\t\tdrivers__device\n\t\tpx4_work_queue\n)\n"),
]


def main():
    root = Path(sys.argv[1])
    changed = set()

    for rel, old, new in EDITS:
        p = root / rel
        text = p.read_text(encoding="utf-8")

        if new in text:
            continue

        if text.count(old) != 1:
            raise SystemExit(f"{rel}: expected 1 match, found {text.count(old)}")

        p.write_text(text.replace(old, new), encoding="utf-8")
        changed.add(rel)

    for rel, _, _ in EDITS:
        print(("changed: " if rel in changed else "already patched: ") + rel)


if __name__ == "__main__":
    main()
