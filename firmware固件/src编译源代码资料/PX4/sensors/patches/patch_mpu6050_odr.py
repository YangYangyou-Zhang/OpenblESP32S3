#!/usr/bin/env python3
"""Run the MPU-60X0 at 500 Hz so the 100 kHz board I2C bus can drain the FIFO.

The MPU-9250 driver assumes a 1 kHz FIFO stream of 12-byte packets (12 kB/s).
This board's sensor bus is a 100 kHz ESP32-S3 I2C controller: it probes and
runs fine at 100 kHz (150 kHz also works, 200 kHz does not answer), but it
cannot move 12 kB/s, so the 512-byte hardware FIFO overflows and resets a few
times per second and the reads sit ~25 samples behind real time.

For the MPU-60X0 family only (WHO_AM_I 0x68), configure SMPLRT_DIV = 1
(1 kHz / (1 + 1) = 500 Hz) and use a 2000 us sample dt everywhere the driver
assumed 1000 us. The MPU-9250 path keeps its upstream 1 kHz behaviour.

Usage: patch_mpu6050_odr.py <px4-root>
"""
import re
import sys
from pathlib import Path

REL_HPP = "src/drivers/imu/invensense/mpu9250/MPU9250_I2C.hpp"
REL_CPP = "src/drivers/imu/invensense/mpu9250/MPU9250_I2C.cpp"
REL_REG = "src/drivers/imu/invensense/mpu9250/InvenSense_MPU9250_registers.hpp"

MARKER = "FIFO_SAMPLE_DT_MPU6050"

CONST_BLOCK = """
\t// MPU-60X0 family on this board: a 12-byte FIFO packet at 1 kHz is
\t// 12 kB/s, more than the 100 kHz board I2C bus can drain, so the FIFO
\t// overflows continuously. Run the chip at 500 Hz (SMPLRT_DIV = 1) with a
\t// matching sample dt.
\tstatic constexpr float FIFO_SAMPLE_DT_MPU6050{1e6f / 500.f};
\tstatic constexpr float GYRO_RATE_MPU6050{1e6f / FIFO_SAMPLE_DT_MPU6050};
\tstatic constexpr uint8_t SMPLRT_DIV_MPU6050{1}; // 1 kHz / (1 + 1) = 500 Hz
"""

MEMBER_BLOCK = """
\t// Runtime FIFO sample period: 1 kHz for the MPU-9250, 500 Hz for MPU-60X0.
\tfloat _fifo_sample_dt{FIFO_SAMPLE_DT};
\tfloat _gyro_rate{GYRO_RATE};
"""

PROBE_BLOCK = """\t_whoami = whoami;

\t// MPU-60X0: 1 kHz FIFO cannot be drained over the 100 kHz bus; drop to
\t// 500 Hz and recompute the schedule (the constructor ran at the default).
\tif (_whoami == WHOAMI_MPU6050) {
\t\t_fifo_sample_dt = FIFO_SAMPLE_DT_MPU6050;
\t\t_gyro_rate = GYRO_RATE_MPU6050;
\t\tConfigureSampleRate(_px4_gyro.get_max_rate_hz());
\t}

\treturn PX4_OK;"""

CONFIGURE_OLD = """bool MPU9250_I2C::Configure()
{
\t// first set and clear all configured register bits
"""

CONFIGURE_NEW = """bool MPU9250_I2C::Configure()
{
\tif (_whoami == WHOAMI_MPU6050) {
\t\t// 500 Hz output data rate: 1 kHz / (1 + SMPLRT_DIV)
\t\tRegisterWrite(Register::SMPLRT_DIV, SMPLRT_DIV_MPU6050);
\t}

\t// first set and clear all configured register bits
"""


def sub_once(text, old, new, label):
    if text.count(old) != 1:
        raise SystemExit(f"{label}: expected 1 match, found {text.count(old)}")
    return text.replace(old, new, 1)


def main():
    root = Path(sys.argv[1])

    # ---- registers: add SMPLRT_DIV -------------------------------------
    p = root / REL_REG
    text = p.read_text(encoding="utf-8")

    if "SMPLRT_DIV" not in text:
        text = sub_once(text, "\tCONFIG             = 0x1A,\n",
                        "\tSMPLRT_DIV         = 0x19, // MPU-60X0 sample rate divider\n"
                        "\tCONFIG             = 0x1A,\n", REL_REG)
        p.write_text(text, encoding="utf-8")
        print("changed:", REL_REG)
    else:
        print("already patched:", REL_REG)

    # ---- header: constants + members -----------------------------------
    p = root / REL_HPP
    text = p.read_text(encoding="utf-8")

    if MARKER not in text:
        pat = r"(?m)^\tstatic constexpr float ACCEL_RATE\{GYRO_RATE / SAMPLES_PER_TRANSFER\};[^\n]*\n"
        if len(re.findall(pat, text)) != 1:
            raise SystemExit(f"{REL_HPP}: ACCEL_RATE anchor not unique")
        text = re.sub(pat, lambda m: m.group(0) + CONST_BLOCK, text, count=1)

        text = sub_once(
            text,
            "\tint32_t _fifo_gyro_samples{static_cast<int32_t>(_fifo_empty_interval_us / (1000000 / GYRO_RATE))};\n",
            "\tint32_t _fifo_gyro_samples{static_cast<int32_t>(_fifo_empty_interval_us / (1000000 / GYRO_RATE))};\n"
            + MEMBER_BLOCK,
            REL_HPP)

        p.write_text(text, encoding="utf-8")
        print("changed:", REL_HPP)
    else:
        print("already patched:", REL_HPP)

    # ---- implementation -------------------------------------------------
    p = root / REL_CPP
    text = p.read_text(encoding="utf-8")

    # repair an earlier revision of this patch: a float was passed straight to
    # a "%.0f" format (double promotion, -Wdouble-promotion -Werror).
    bad_print = '\tPX4_INFO("FIFO sample dt: %.0f us (%.0f Hz ODR)", _fifo_sample_dt, 1e6f / _fifo_sample_dt);'
    if bad_print in text:
        p.write_text(text.replace(bad_print,
                                  '\tPX4_INFO("FIFO sample dt: %.0f us (%.0f Hz ODR)", (double)_fifo_sample_dt, (double)(1e6f / _fifo_sample_dt));'),
                     encoding="utf-8")
        text = text.replace(bad_print,
                            '\tPX4_INFO("FIFO sample dt: %.0f us (%.0f Hz ODR)", (double)_fifo_sample_dt, (double)(1e6f / _fifo_sample_dt));')
        print("repaired:", REL_CPP + " print_status")

    if MARKER not in text:
        text = sub_once(text,
                        "\t_whoami = whoami;\n\n\treturn PX4_OK;",
                        PROBE_BLOCK, REL_CPP + " probe")

        text = sub_once(text,
                        "\tconst float min_interval = FIFO_SAMPLE_DT * SAMPLES_PER_TRANSFER;",
                        "\tconst float min_interval = _fifo_sample_dt * SAMPLES_PER_TRANSFER;",
                        REL_CPP + " min_interval")

        text = sub_once(
            text,
            "\t_fifo_gyro_samples = roundf(math::min((float)_fifo_empty_interval_us / (1e6f / GYRO_RATE), (float)FIFO_MAX_SAMPLES));",
            "\t_fifo_gyro_samples = roundf(math::min((float)_fifo_empty_interval_us / (1e6f / _gyro_rate), (float)FIFO_MAX_SAMPLES));",
            REL_CPP + " fifo_gyro_samples")

        text = sub_once(text,
                        "\t_fifo_empty_interval_us = _fifo_gyro_samples * (1e6f / GYRO_RATE);",
                        "\t_fifo_empty_interval_us = _fifo_gyro_samples * (1e6f / _gyro_rate);",
                        REL_CPP + " fifo_empty_interval")

        text = sub_once(text,
                        "\t\t\t\t\ttimestamp_sample -= static_cast<int>(FIFO_SAMPLE_DT);",
                        "\t\t\t\t\ttimestamp_sample -= static_cast<int>(_fifo_sample_dt);",
                        REL_CPP + " jitter")

        text = sub_once(text,
                        "\taccel.dt = FIFO_SAMPLE_DT * SAMPLES_PER_TRANSFER;",
                        "\taccel.dt = _fifo_sample_dt * SAMPLES_PER_TRANSFER;",
                        REL_CPP + " accel.dt")

        text = sub_once(text,
                        "\tgyro.dt = FIFO_SAMPLE_DT;",
                        "\tgyro.dt = _fifo_sample_dt;",
                        REL_CPP + " gyro.dt")

        text = sub_once(text, CONFIGURE_OLD, CONFIGURE_NEW, REL_CPP + " Configure")

        text = sub_once(
            text,
            '\tPX4_INFO("FIFO empty interval: %d us (%.1f Hz)", _fifo_empty_interval_us, 1e6 / _fifo_empty_interval_us);\n',
            '\tPX4_INFO("FIFO empty interval: %d us (%.1f Hz)", _fifo_empty_interval_us, 1e6 / _fifo_empty_interval_us);\n'
            '\tPX4_INFO("FIFO sample dt: %.0f us (%.0f Hz ODR)", (double)_fifo_sample_dt, (double)(1e6f / _fifo_sample_dt));\n',
            REL_CPP + " print_status")

        p.write_text(text, encoding="utf-8")
        print("changed:", REL_CPP)
    else:
        print("already patched:", REL_CPP)


if __name__ == "__main__":
    main()
