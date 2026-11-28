#!/usr/bin/env python3
"""Let the MPU9250 I2C driver bring up an MPU-60X0-class part (WHO_AM_I 0x68).

The board IMU answers 0x68, so it is an MPU-6050/MPU-6000-class chip, not an
MPU-9250 (0x71). Both parts share the register map this driver uses (CONFIG,
GYRO_CONFIG, ACCEL_CONFIG, FIFO_EN, INT_*, USER_CTRL, the 12-byte FIFO packet),
but differ in:

  * WHO_AM_I:            0x68 instead of 0x71
  * PWR_MGMT_1 reset:    0x40 (sleep) instead of 0x01
  * ACCEL_CONFIG2:       absent; the accel DLPF lives in CONFIG[5:3],
                         and reserved-register writes are not read back
  * temperature:         raw/340 + 36.53 instead of raw/333.87 + 21

Everything else is left as upstream. The chip id is latched in _whoami by
probe() and the three deviations are gated on it, so a real MPU-9250 keeps
the original behaviour.

Usage: patch_mpu6050_i2c.py <px4-root>
"""
import sys
from pathlib import Path

REL_HPP = "src/drivers/imu/invensense/mpu9250/MPU9250_I2C.hpp"
REL_CPP = "src/drivers/imu/invensense/mpu9250/MPU9250_I2C.cpp"

EDITS = [
    (REL_HPP,
     "\tvoid exit_and_cleanup() override;\n",
     "\tvoid exit_and_cleanup() override;\n"
     "\n"
     "\t// MPU-60X0 family: same register map, different chip id/reset values.\n"
     "\tstatic constexpr uint8_t WHOAMI_MPU6050{0x68};\n"
     "\tstatic constexpr float TEMPERATURE_SENSITIVITY_MPU6050{340.f}; // LSB/C\n"
     "\tstatic constexpr float TEMPERATURE_OFFSET_MPU6050{36.53f}; // C\n"),
    (REL_HPP,
     "\tbool RegisterCheck(const register_config_t &reg_cfg);\n",
     "\tbool RegisterCheck(const register_config_t &reg_cfg);\n"
     "\n"
     "\t// ACCEL_CONFIG2 does not exist on the MPU-60X0 family.\n"
     "\tbool skip_configure_register(Register reg) const\n"
     "\t{\n"
     "\t\treturn (_whoami == WHOAMI_MPU6050) && (reg == Register::ACCEL_CONFIG2);\n"
     "\t}\n"),
    (REL_HPP,
     "\tuint8_t _checked_register{0};\n",
     "\tuint8_t _checked_register{0};\n"
     "\tuint8_t _whoami{WHOAMI};\n"),
    (REL_CPP,
     "int MPU9250_I2C::probe()\n"
     "{\n"
     "\tconst uint8_t whoami = RegisterRead(Register::WHO_AM_I);\n"
     "\n"
     "\tif (whoami != WHOAMI) {\n"
     "\t\tDEVICE_DEBUG(\"unexpected WHO_AM_I 0x%02x\", whoami);\n"
     "\t\treturn PX4_ERROR;\n"
     "\t}\n"
     "\n"
     "\treturn PX4_OK;\n"
     "}\n",
     "int MPU9250_I2C::probe()\n"
     "{\n"
     "\tconst uint8_t whoami = RegisterRead(Register::WHO_AM_I);\n"
     "\n"
     "\t// MPU-60X0 (0x68) shares the registers used here with the MPU-9250 (0x71).\n"
     "\tif (whoami != WHOAMI && whoami != WHOAMI_MPU6050) {\n"
     "\t\tDEVICE_DEBUG(\"unexpected WHO_AM_I 0x%02x\", whoami);\n"
     "\t\treturn PX4_ERROR;\n"
     "\t}\n"
     "\n"
     "\t_whoami = whoami;\n"
     "\n"
     "\treturn PX4_OK;\n"
     "}\n"),
    (REL_CPP,
     "\t\tif ((RegisterRead(Register::WHO_AM_I) == WHOAMI)\n"
     "\t\t    && (RegisterRead(Register::PWR_MGMT_1) == 0x01)) {\n",
     "\t\t// MPU-9250 resets PWR_MGMT_1 to 0x01; the MPU-60X0 family to 0x40.\n"
     "\t\t// Read it per comparison: a local here would cross the next case label.\n"
     "\t\tif ((RegisterRead(Register::WHO_AM_I) == _whoami)\n"
     "\t\t    && (RegisterRead(Register::PWR_MGMT_1) == 0x01 || RegisterRead(Register::PWR_MGMT_1) == 0x40)) {\n"),
    (REL_CPP,
     "\t// first set and clear all configured register bits\n"
     "\tfor (const auto &reg_cfg : _register_cfg) {\n"
     "\t\tRegisterSetAndClearBits(reg_cfg.reg, reg_cfg.set_bits, reg_cfg.clear_bits);\n"
     "\t}\n"
     "\n"
     "\t// now check that all are configured\n"
     "\tbool success = true;\n"
     "\n"
     "\tfor (const auto &reg_cfg : _register_cfg) {\n"
     "\t\tif (!RegisterCheck(reg_cfg)) {\n"
     "\t\t\tsuccess = false;\n"
     "\t\t}\n"
     "\t}\n",
     "\t// first set and clear all configured register bits\n"
     "\tfor (const auto &reg_cfg : _register_cfg) {\n"
     "\t\tif (skip_configure_register(reg_cfg.reg)) {\n"
     "\t\t\tcontinue;\n"
     "\t\t}\n"
     "\n"
     "\t\tRegisterSetAndClearBits(reg_cfg.reg, reg_cfg.set_bits, reg_cfg.clear_bits);\n"
     "\t}\n"
     "\n"
     "\t// now check that all are configured\n"
     "\tbool success = true;\n"
     "\n"
     "\tfor (const auto &reg_cfg : _register_cfg) {\n"
     "\t\tif (skip_configure_register(reg_cfg.reg)) {\n"
     "\t\t\tcontinue;\n"
     "\t\t}\n"
     "\n"
     "\t\tif (!RegisterCheck(reg_cfg)) {\n"
     "\t\t\tsuccess = false;\n"
     "\t\t}\n"
     "\t}\n"),
    (REL_CPP,
     "\t\t\t\tif (RegisterCheck(_register_cfg[_checked_register])) {\n",
     "\t\t\t\tif (skip_configure_register(_register_cfg[_checked_register].reg)\n"
     "\t\t\t\t    || RegisterCheck(_register_cfg[_checked_register])) {\n"),
    (REL_CPP,
     "\tconst int16_t TEMP_OUT = combine(temperature_buf[0], temperature_buf[1]);\n"
     "\tconst float TEMP_degC = (TEMP_OUT / TEMPERATURE_SENSITIVITY) + TEMPERATURE_OFFSET;\n",
     "\tconst int16_t TEMP_OUT = combine(temperature_buf[0], temperature_buf[1]);\n"
     "\n"
     "\t// The MPU-60X0 family uses a different temperature scale.\n"
     "\tconst float sensitivity = (_whoami == WHOAMI_MPU6050)\n"
     "\t\t\t\t  ? TEMPERATURE_SENSITIVITY_MPU6050 : TEMPERATURE_SENSITIVITY;\n"
     "\tconst float offset = (_whoami == WHOAMI_MPU6050)\n"
     "\t\t\t     ? TEMPERATURE_OFFSET_MPU6050 : TEMPERATURE_OFFSET;\n"
     "\tconst float TEMP_degC = (TEMP_OUT / sensitivity) + offset;\n"),
]


def main():
    root = Path(sys.argv[1])
    changed = set()

    for rel, old, new in EDITS:
        p = root / rel
        text = p.read_text(encoding="utf-8")

        if new in text or (rel in changed and old not in text):
            continue

        if text.count(old) != 1:
            raise SystemExit(f"{rel}: expected 1 match, found {text.count(old)}")

        p.write_text(text.replace(old, new), encoding="utf-8")
        changed.add(rel)

    for rel in (REL_HPP, REL_CPP):
        print(("changed: " if rel in changed else "already patched: ") + rel)


if __name__ == "__main__":
    main()
