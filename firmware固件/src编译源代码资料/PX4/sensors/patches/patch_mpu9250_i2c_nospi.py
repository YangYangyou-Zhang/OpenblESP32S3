#!/usr/bin/env python3
"""Build mpu9250_i2c on a target without the SPI framework (CONFIG_SPI off).

Upstream assumes every board enables CONFIG_SPI, so the I2C variant uses
spi_drdy_gpio_t and config.drdy_gpio, which only exist under CONFIG_SPI, and
the same CMakeLists registers an SPI variant that needs device::SPI.

For this board (no SPI controllers, no SPI framework):

  * MPU9250_I2C.hpp/.cpp: fall back to uint32_t and a zero DRDY pin
  * mpu9250/CMakeLists.txt: do not register the SPI module at all
    (its main would also enter the builtin registry otherwise)

Usage: patch_mpu9250_i2c_nospi.py <px4-root>
"""
import sys
from pathlib import Path

REL_HPP = "src/drivers/imu/invensense/mpu9250/MPU9250_I2C.hpp"
REL_CPP = "src/drivers/imu/invensense/mpu9250/MPU9250_I2C.cpp"
REL_CMAKE = "src/drivers/imu/invensense/mpu9250/CMakeLists.txt"

SPI_MODULE = """px4_add_module(
\tMODULE drivers__imu__invensense__mpu9250
\tMAIN mpu9250
\tCOMPILE_FLAGS
\tSRCS
\t\tAKM_AK8963_registers.hpp
\t\tInvenSense_MPU9250_registers.hpp
\t\tMPU9250_AK8963.cpp
\t\tMPU9250_AK8963.hpp
\t\tMPU9250.cpp
\t\tMPU9250.hpp
\t\tmpu9250_main.cpp
\tDEPENDS
\t\tdrivers_accelerometer
\t\tdrivers_gyroscope
\t\tdrivers_magnetometer
\t\tpx4_work_queue
)
"""

SPI_MODULE_GUARDED = "if(CONFIG_SPI)\n" + SPI_MODULE + "endif()\n"

EDITS = [
    (REL_HPP,
     "\tconst spi_drdy_gpio_t _drdy_gpio;\n",
     "#if defined(CONFIG_SPI)\n"
     "\tconst spi_drdy_gpio_t _drdy_gpio;\n"
     "#else\n"
     "\t// The type lives in px4_platform_common/spi.h, which is only\n"
     "\t// included with CONFIG_SPI; this target has no SPI framework.\n"
     "\tconst uint32_t _drdy_gpio;\n"
     "#endif\n"),
    (REL_CPP,
     "\t_drdy_gpio(config.drdy_gpio),\n",
     "#if defined(CONFIG_SPI)\n"
     "\t_drdy_gpio(config.drdy_gpio),\n"
     "#else\n"
     "\t_drdy_gpio(0),\n"
     "#endif\n"),
    (REL_CMAKE,
     SPI_MODULE,
     SPI_MODULE_GUARDED),
    # esp32s3_gpiosetevent lives in the arch io_pins library, which this board
    # does not build (no CONFIG_DEV_GPIO). The DRDY path is unreachable here
    # anyway: the pin is 0 and DataReadyInterruptConfigure() returns false.
    (REL_CPP,
     "bool MPU9250_I2C::DataReadyInterruptConfigure()\n"
     "{\n"
     "\t// TODO\n"
     "\treturn false;\n"
     "\n"
     "\tif (_drdy_gpio == 0) {\n"
     "\t\treturn false;\n"
     "\t}\n"
     "\n"
     "\t// Setup data ready on falling edge\n"
     "\treturn px4_arch_gpiosetevent(_drdy_gpio, false, true, true, &DataReadyInterruptCallback, this) == 0;\n"
     "}\n"
     "\n"
     "bool MPU9250_I2C::DataReadyInterruptDisable()\n"
     "{\n"
     "\tif (_drdy_gpio == 0) {\n"
     "\t\treturn false;\n"
     "\t}\n"
     "\n"
     "\treturn px4_arch_gpiosetevent(_drdy_gpio, false, false, false, nullptr, nullptr) == 0;\n"
     "}\n",
     "bool MPU9250_I2C::DataReadyInterruptConfigure()\n"
     "{\n"
     "#if defined(CONFIG_SPI)\n"
     "\t// TODO\n"
     "\treturn false;\n"
     "\n"
     "\tif (_drdy_gpio == 0) {\n"
     "\t\treturn false;\n"
     "\t}\n"
     "\n"
     "\t// Setup data ready on falling edge\n"
     "\treturn px4_arch_gpiosetevent(_drdy_gpio, false, true, true, &DataReadyInterruptCallback, this) == 0;\n"
     "#else\n"
     "\treturn false;\n"
     "#endif\n"
     "}\n"
     "\n"
     "bool MPU9250_I2C::DataReadyInterruptDisable()\n"
     "{\n"
     "#if defined(CONFIG_SPI)\n"
     "\tif (_drdy_gpio == 0) {\n"
     "\t\treturn false;\n"
     "\t}\n"
     "\n"
     "\treturn px4_arch_gpiosetevent(_drdy_gpio, false, false, false, nullptr, nullptr) == 0;\n"
     "#else\n"
     "\treturn false;\n"
     "#endif\n"
     "}\n"),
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

    for rel in (REL_HPP, REL_CPP, REL_CMAKE):
        print(("changed: " if rel in changed else "already patched: ") + rel)


if __name__ == "__main__":
    main()
