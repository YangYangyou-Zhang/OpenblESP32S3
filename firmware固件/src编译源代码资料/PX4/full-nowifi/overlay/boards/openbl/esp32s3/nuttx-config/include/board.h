/* SPDX-License-Identifier: BSD-3-Clause */
#pragma once

#include <nuttx/config.h>

/* Deliberately no board LEDs, chip selects, radio pins or motor pin aliases. */
#if !defined(CONFIG_UART0_SERIAL_CONSOLE) && !defined(CONFIG_OTHER_SERIAL_CONSOLE) && \
    !(defined(CONFIG_NO_SERIAL_CONSOLE) && !defined(CONFIG_DEV_CONSOLE))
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

/* UART1 is the GPS port: TX17/RX18, 115200 8N1, no flow control. */
#if defined(CONFIG_ESP32S3_UART1) && \
    (CONFIG_ESP32S3_UART1_TXPIN != 17 || CONFIG_ESP32S3_UART1_RXPIN != 18 || \
     !defined(CONFIG_UART1_BAUD) || CONFIG_UART1_BAUD != 115200 || \
     CONFIG_UART1_BITS != 8 || CONFIG_UART1_PARITY != 0 || CONFIG_UART1_2STOP != 0 || \
     defined(CONFIG_UART1_IFLOWCONTROL) || defined(CONFIG_UART1_OFLOWCONTROL))
# error "UART1 is the GPS port: TX17/RX18 115200 8N1 without flow control"
#endif

/* UART2 is the TEL1 MAVLink port on the full target: TX21/RX12, 115200 8N1,
 * no flow control. GPIO2 (the original TEL1 TX) is the battery ADC.
 */
#if defined(CONFIG_ESP32S3_UART2) && \
    (CONFIG_ESP32S3_UART2_TXPIN != 21 || CONFIG_ESP32S3_UART2_RXPIN != 12 || \
     !defined(CONFIG_UART2_BAUD) || CONFIG_UART2_BAUD != 115200 || \
     CONFIG_UART2_BITS != 8 || CONFIG_UART2_PARITY != 0 || CONFIG_UART2_2STOP != 0 || \
     defined(CONFIG_UART2_IFLOWCONTROL) || defined(CONFIG_UART2_OFLOWCONTROL))
# error "UART2 is the TEL1 port: TX21/RX12 115200 8N1 without flow control"
#endif

/* Brushed outputs: 8 LEDC channels from two timer groups. */
#if defined(CONFIG_ESP32S3_LEDC) && \
    (!defined(CONFIG_PWM_MULTICHAN) || !defined(CONFIG_PWM_NCHANNELS) || CONFIG_PWM_NCHANNELS < 8)
# error "brushed outputs require PWM multichannel with at least 8 channels per timer"
#endif

#if defined(CONFIG_ARCH_LEDS) || defined(CONFIG_DEV_GPIO) || \
    defined(CONFIG_ESP_MCPWM) || defined(CONFIG_ESP_RMT) || \
    defined(CONFIG_ESP32S3_SPI2) || defined(CONFIG_ESP32S3_SPI3) || defined(CONFIG_ESP32S3_SDMMC) || \
     /* WiFi allowed by the wifi target */ \
    defined(CONFIG_I2C_DRIVER)
# error "a peripheral outside the bench profile is enabled"
#endif
