/****************************************************************************
 *
 *   Copyright (c) 2013-2016 PX4 Development Team. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 * 3. Neither the name PX4 nor the names of its contributors may be
 *    used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ****************************************************************************/

#pragma once

#include <px4_platform_common/px4_config.h>
#include <arch/board/board.h>

/* The fork's S3 HRT uses timer group 0/timer 0; NuttX ticks use SYSTIMER. */
#define HRT_TIMER 0
#define BOARD_NUMBER_BRICKS 0

/* Brushed motor outputs: 8 LEDC channels on RCOUT GPIO1/3/4/5/6/7/8/9.
 * Timer 0 = channels 0-4, timer 1 = channels 5-7.  The board's motor
 * drivers take a duty cycle, so pwm_servo.c maps 1000..2000 us to 0..100%.
 */
#define BOARD_NUM_IO_TIMERS 2
#define DIRECT_PWM_OUTPUT_CHANNELS 8
#define BOARD_BRUSHED_PWM 1

/* The MAVLink transmit loop registers once versus the 1 ms HRT. At 60 ms the
 * 20 kB/s network instances poll at about 17 Hz, leaving CPU for flight code.
 */
#define BOARD_MAVLINK_MIN_INTERVAL_US 60000

/* PX4 otherwise sends the general-call software reset to every bus before rcS. */
#define BOARD_I2C_LATEINIT 1
#define OPENBL_DIAG_I2C_BUS 1
#define OPENBL_AUX_I2C_BUS 2

#ifndef __ASSEMBLY__
/* PX4 indexes logical buses from 1. The fork's ESP32 HAL passes them through
 * unchanged, while NuttX uses controller numbers starting at 0. Override the
 * mapping HERE, after the architecture header; never alias any other bus.
 * Bus 1 is the on-board I2C0 (SDA11/SCL10); bus 2 is the external I2C1
 * (SDA40/SCL41) when the full target enables it.
 */
static inline struct i2c_master_s *openbl_diag_i2cbus_initialize(int bus)
{
	if (bus == OPENBL_DIAG_I2C_BUS) {
		return esp32s3_i2cbus_initialize(ESP32S3_I2C0);
	}

#ifdef CONFIG_ESP32S3_I2C1

	if (bus == OPENBL_AUX_I2C_BUS) {
		return esp32s3_i2cbus_initialize(ESP32S3_I2C1);
	}

#endif

	return NULL;
}

#undef px4_i2cbus_initialize
#define px4_i2cbus_initialize(bus) openbl_diag_i2cbus_initialize(bus)

#include <px4_platform_common/board_common.h>
#endif
