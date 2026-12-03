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
#include <errno.h>
#include <esp32s3_rt_timer.h>
#include <esp32s3_spiflash.h>
#include <esp32s3_spiflash_mtd.h>
#include <esp32s3_start.h>
#include <lib/parameters/param.h>
#include <nuttx/board.h>
#include <nshlib/nshlib.h>
#include <nuttx/drivers/drivers.h>
#include <nuttx/mtd/mtd.h>
#include <pthread.h>
#include <px4_platform_common/init.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <syslog.h>

#include "openbl_wifi_flash.h"

#define OPENBL_PARAM_PART_OFFSET 0x410000u
#define OPENBL_PARAM_PART_SIZE   0x40000u
#define OPENBL_PARAM_FILE        "/mnt/params/params.txt"

static pthread_once_t g_init = PTHREAD_ONCE_INIT;
static pthread_once_t g_spiflash_init = PTHREAD_ONCE_INIT;
static int g_px4_rc;
static int g_spiflash_rc = -ENODEV;
static int g_wifi_ready;

void esp32s3_board_initialize(void)
{
	/* The PWM module initializes the LEDC outputs during rcS. */
}

static void start_spiflash(void)
{
	g_spiflash_rc = esp32s3_spiflash_init();
}

/* Shared by the parameter volume and the separately validated WiFi A/B store.
 * A second NSH session or a credential operation must not reinitialize flash. */
int ow_board_spiflash_rc(void)
{
	const int rc = pthread_once(&g_spiflash_init, start_spiflash);
	return rc == 0 ? g_spiflash_rc : -rc;
}

static int mount_params(void)
{
	int rc = ow_board_spiflash_rc();
	if (rc != 0) {
		return rc;
	}

	struct mtd_dev_s *raw = esp32s3_spiflash_mtd();
	struct mtd_geometry_s geometry;
	if (!raw || MTD_IOCTL(raw, MTDIOC_GEOMETRY, (unsigned long)&geometry) != 0
	    || geometry.blocksize != 256 || geometry.erasesize != 4096
	    || geometry.neraseblocks != 0x1000000u / 4096) {
		return -EINVAL;
	}
	if (esp32s3_flash_encryption_enabled()) {
		return -ENOTSUP;
	}

	struct mtd_dev_s *mtd = esp32s3_spiflash_alloc_mtdpart(
		OPENBL_PARAM_PART_OFFSET, OPENBL_PARAM_PART_SIZE, false);
	if (!mtd) {
		return -ENOMEM;
	}
	if (MTD_IOCTL(mtd, MTDIOC_GEOMETRY, (unsigned long)&geometry) != 0
	    || geometry.blocksize != 256 || geometry.erasesize != 4096
	    || geometry.neraseblocks != OPENBL_PARAM_PART_SIZE / 4096) {
		return -EINVAL;
	}

	rc = register_mtddriver("/dev/mtdparams", mtd, 0600, NULL);
	if (rc != 0) {
		return rc;
	}
	if (mkdir("/mnt", 0755) < 0 && errno != EEXIST) {
		return -errno;
	}
	if (mkdir("/mnt/params", 0755) < 0 && errno != EEXIST) {
		return -errno;
	}

	/* Never format unknown existing contents, even when mounting fails. */
	return nx_mount("/dev/mtdparams", "/mnt/params", "littlefs", 0, NULL);
}

static void start_platform(void)
{
	const int timer = esp32s3_rt_timer_init();
	if (timer < 0) {
		syslog(LOG_ERR, "WiFi disabled: RT timer setup failed (%d)\n", timer);
	}
	const int storage = mount_params();
	if (storage != 0) {
		syslog(LOG_ERR, "Parameter storage mount failed (%d): autosave disabled; no formatting attempted\n", storage);
	}

	/* Select the file before the platform creates its in-RAM parameter store. */
	const int default_file = param_set_default_file(OPENBL_PARAM_FILE);
	const bool file_ready = default_file == 0 && param_get_default_file() != NULL;
	if (!file_ready) {
		syslog(LOG_ERR, "Parameter file selection failed: autosave disabled\n");
	}
	g_px4_rc = px4_platform_init();
	if (g_px4_rc == 0) {
		param_control_autosave(false);
		if (storage == 0 && file_ready) {
			const int loaded = param_load_default();
			if (loaded >= 0) {
				/* 1 means no saved file yet; compiled defaults are valid. */
				param_control_autosave(true);
			} else {
				syslog(LOG_ERR, "Parameter load failed (%d): autosave disabled; existing file preserved\n", loaded);
			}
		}
		g_wifi_ready = timer == 0;
	}
}

int ow_board_wifi_ready(void)
{
	return g_wifi_ready;
}

int board_app_initialize(uintptr_t arg)
{
	(void)arg;
	const int rc = pthread_once(&g_init, start_platform);
	return rc == 0 ? g_px4_rc : -rc;
}

/* Initialize the platform and rcS once, without a permanent interactive shell.
 * Idle stdio is /dev/null; MAVLink Console supplies its own transient pipes. */
int openbl_boot_main(int argc, char *argv[])
{
	(void)argc;
	(void)argv;
	nsh_initialize();
	return 0;
}
