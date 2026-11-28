#!/usr/bin/env python3
"""Let the new openbl_esp32s3_sensors target use the Openbl build paths.

The fork gates several build steps on the exact config name:
  * no Git checkout: pinned version header + submodule pins
  * no vendor Wi-Fi/PHY archives, group fix, elf2image flash args
  * openbl_<label>_bin output target instead of a .px4 package
Widen every "^(diag|gcs)$" pattern to include "sensors".

Usage: patch_config_names.py <px4-root>
"""
import sys
from pathlib import Path

OLD = "^openbl_esp32s3_(diag|gcs)$"
NEW = "^openbl_esp32s3_(diag|gcs|sensors)$"

FILES = [
    "CMakeLists.txt",
    "src/lib/version/CMakeLists.txt",
    "cmake/px4_git.cmake",
    "platforms/nuttx/cmake/init.cmake",
    "platforms/nuttx/CMakeLists.txt",
    "ROMFS/CMakeLists.txt",
]


def main():
    root = Path(sys.argv[1])

    for rel in FILES:
        p = root / rel
        text = p.read_text(encoding="utf-8")
        count = text.count(OLD)

        if count == 0:
            if NEW in text:
                print(f"already patched: {rel}")
            else:
                raise SystemExit(f"{rel}: pattern not found")
            continue

        p.write_text(text.replace(OLD, NEW), encoding="utf-8")
        print(f"changed: {rel} ({count} site(s))")


if __name__ == "__main__":
    main()
