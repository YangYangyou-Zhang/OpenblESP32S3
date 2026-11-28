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

/* PX4 otherwise sends the general-call software reset to every bus before rcS. */
#define BOARD_I2C_LATEINIT 1
#define OPENBL_DIAG_I2C_BUS 1

#ifndef __ASSEMBLY__
/* PX4 indexes logical buses from 1. The fork's ESP32 HAL passes them through
 * unchanged, while NuttX uses controller numbers starting at 0. Override the
 * mapping HERE, after the architecture header; never alias any other bus.
 */
static inline struct i2c_master_s *openbl_diag_i2cbus_initialize(int bus)
{
	return bus == OPENBL_DIAG_I2C_BUS ? esp32s3_i2cbus_initialize(ESP32S3_I2C0) : NULL;
}

#undef px4_i2cbus_initialize
#define px4_i2cbus_initialize(bus) openbl_diag_i2cbus_initialize(bus)

#include <px4_platform_common/board_common.h>
#endif
