/* SPDX-License-Identifier: BSD-3-Clause */
#pragma once

#include <nuttx/config.h>

/* Deliberately no board LEDs, chip selects, radio pins or motor pin aliases. */
#if !defined(CONFIG_UART0_SERIAL_CONSOLE) && !defined(CONFIG_OTHER_SERIAL_CONSOLE)
# error "diag requires a console: UART0 or USB-Serial/JTAG"
#endif

#if defined(CONFIG_OTHER_SERIAL_CONSOLE) && !defined(CONFIG_ESP32S3_USBSERIAL)
# error "OTHER_SERIAL_CONSOLE on this board must be the USB-Serial/JTAG console"
#endif

#if !defined(CONFIG_ESP32S3_UART0) || \
    CONFIG_ESP32S3_UART0_TXPIN != 43 || CONFIG_ESP32S3_UART0_RXPIN != 44 || \
    CONFIG_UART0_BAUD != 115200 || CONFIG_UART0_BITS != 8 || CONFIG_UART0_PARITY != 0 || \
    CONFIG_UART0_2STOP != 0 || defined(CONFIG_UART0_IFLOWCONTROL) || defined(CONFIG_UART0_OFLOWCONTROL)
# error "diag requires UART0 TX43/RX44 115200 8N1 without flow control"
#endif

#if !defined(CONFIG_ESP32S3_TIMER0) || !defined(CONFIG_ESP32S3_I2C0_MASTER_MODE) || \
    CONFIG_ESP32S3_I2C0_SDAPIN != 11 || CONFIG_ESP32S3_I2C0_SCLPIN != 10
# error "diag1 requires HRT timer 0 and hardware I2C0 SDA11/SCL10"
#endif

#if defined(CONFIG_ARCH_LEDS) || defined(CONFIG_DEV_GPIO) || defined(CONFIG_PWM) || \
    defined(CONFIG_ESP32S3_LEDC) || defined(CONFIG_ESP_MCPWM) || defined(CONFIG_ESP_RMT) || \
    defined(CONFIG_ESP32S3_SPI2) || defined(CONFIG_ESP32S3_SPI3) || defined(CONFIG_ESP32S3_SDMMC) || \
    defined(CONFIG_ESP32S3_SPIFLASH) || defined(CONFIG_MTD) || defined(CONFIG_ESPRESSIF_WIFI) || \
    defined(CONFIG_ESP32S3_UART1) || defined(CONFIG_ESP32S3_UART2) || defined(CONFIG_ESP32S3_I2C1) || \
    defined(CONFIG_I2C_DRIVER) || defined(CONFIG_I2C_RESET)
# error "a peripheral outside the diag1 bench profile is enabled"
#endif
