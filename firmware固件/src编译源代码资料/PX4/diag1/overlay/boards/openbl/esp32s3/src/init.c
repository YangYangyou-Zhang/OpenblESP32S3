/****************************************************************************
 *
 *   Copyright (c) 2012-2016 PX4 Development Team. All rights reserved.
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

#include <board_config.h>
#include <esp32s3_start.h>
#include <nuttx/board.h>
#include <pthread.h>
#include <px4_platform_common/init.h>
#include <lib/parameters/param.h>

void esp32s3_board_initialize(void)
{
	/* Called before drivers: do not configure or drive any board GPIO here. */
}

static pthread_once_t init_once = PTHREAD_ONCE_INIT;
static int init_result;

static void start_px4(void)
{
	/* Brings up HRT, PX4 work queues, the parameter store in RAM and uORB.
	 * BOARD_I2C_LATEINIT keeps the pins untouched until openbl_diag whoami.
	 * Do not call px4_platform_configure(): no MTD manifest for this board.
	 */
	init_result = px4_platform_init();

	if (init_result == 0) {
		param_control_autosave(false);
	}
}

int board_app_initialize(uintptr_t arg)
{
	(void)arg;
	/* Starting another NSH calls BOARDIOC_INIT again. HRT must own timer 0 once. */
	const int err = pthread_once(&init_once, start_px4);
	return err == 0 ? init_result : -err;
}
