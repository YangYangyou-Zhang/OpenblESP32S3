#!/usr/bin/env python3
"""Compile real takeoff_check.cpp against strict doubles in four configurations.

Usage: python3 run_takeoff_tests.py /path/to/ardupilot [--expect-original-bug]
The baseline run must fail only for a non-telemetry multicopter. This harness
cannot validate flight performance, motor hardware, or the rest of ArduPilot.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_tree", type=Path)
    parser.add_argument("--expect-original-bug", action="store_true")
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    source = args.source_tree / "ArduCopter" / "takeoff_check.cpp"
    if not source.is_file():
        parser.error(f"missing {source}")
    compiler = shutil.which("g++")
    if not compiler:
        parser.error("g++ is required")
    errors = 0
    with tempfile.TemporaryDirectory(prefix="openbl-takeoff-test-") as tmp:
        build = Path(tmp)
        shutil.copyfile(source, build / "takeoff_check.cpp")
        for name in ("Copter.h", "takeoff_check_test.cpp"):
            shutil.copyfile(tests / name, build / name)
        for telemetry, frame in ((0, 1), (1, 1), (0, 2), (1, 2)):
            exe = build / f"test-{telemetry}-{frame}"
            cmd = [compiler, "-std=c++11", "-Wall", "-Wextra", "-Werror", "-O0",
                   f"-DHAL_WITH_ESC_TELEM={telemetry}", f"-DFRAME_CONFIG={frame}",
                   str(build / "takeoff_check.cpp"), str(build / "takeoff_check_test.cpp"), "-o", str(exe)]
            subprocess.run(cmd, check=True)
            result = subprocess.run([str(exe)], check=False)
            should_fail = args.expect_original_bug and telemetry == 0 and frame == 1
            if (result.returncode == 1 if should_fail else result.returncode == 0):
                print("Expected baseline failure reproduced" if should_fail else "Configuration passed", flush=True)
            else:
                errors += 1
    if errors:
        raise SystemExit(f"{errors} unexpected result(s)")
    print("PASS: actual source compiled and all four results matched expectations")


if __name__ == "__main__":
    main()
