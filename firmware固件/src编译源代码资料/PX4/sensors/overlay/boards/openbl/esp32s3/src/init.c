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
#include <unistd.h>
#include <syslog.h>
#include <px4_platform_common/init.h>
#include <lib/parameters/param.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <nuttx/drivers/drivers.h>
#include <nuttx/mtd/mtd.h>
#include <esp32s3_spiflash.h>
#include <esp32s3_spiflash_mtd.h>
#include <esp32s3_rt_timer.h>

#ifdef CONFIG_ESPRESSIF_WIFI
#  include <syslog.h>
#  include <arpa/inet.h>
#  include <espressif/esp_wlan.h>
#  include <netutils/netlib.h>
#  include <wireless/wapi.h>

/* Result codes of the WiFi bring-up, printed by 'openbl_diag wifi'. */
int openbl_wifi_rc[8] = { -100, -100, -100, -100, -100, -100, -100, -100 };
#endif

void esp32s3_board_initialize(void)
{
	/* Called before drivers: do not configure or drive any board GPIO here. */
}

/* Parameters live in one file on a LittleFS volume over the 256 KB
 * 'params' partition (0x410000), so every parameter is saved and
 * restored as a single blob. */
#define OPENBL_PARAM_PART_OFFSET 0x410000u
#define OPENBL_PARAM_PART_SIZE   0x40000u
#define OPENBL_PARAM_FILE        "/mnt/params/params.txt"

int openbl_storage_rc[3];

static void openbl_storage_init(void)
{
	openbl_storage_rc[0] = esp32s3_spiflash_init();

	if (openbl_storage_rc[0] < 0) {
		return;
	}

	struct mtd_dev_s *mtd = esp32s3_spiflash_alloc_mtdpart(
		OPENBL_PARAM_PART_OFFSET, OPENBL_PARAM_PART_SIZE, false);

	if (mtd == NULL) {
		openbl_storage_rc[0] = -ENOMEM;
		return;
	}

	openbl_storage_rc[1] = register_mtddriver("/dev/mtdparams", mtd, 0755, NULL);
	mkdir("/mnt", 0755);
	mkdir("/mnt/params", 0755);
	openbl_storage_rc[2] = nx_mount("/dev/mtdparams", "/mnt/params", "littlefs", 0, NULL);

	if (openbl_storage_rc[2] < 0) {
		openbl_storage_rc[2] = nx_mount("/dev/mtdparams", "/mnt/params", "littlefs", 0, "forceformat");
	}
}

static pthread_once_t init_once = PTHREAD_ONCE_INIT;
static int init_result;

static void start_px4(void)
{
	/* Load/save the whole parameter set from the LittleFS file. */
	param_set_default_file(OPENBL_PARAM_FILE);

	/* Brings up HRT, PX4 work queues, the parameter store in RAM and uORB.
	 * BOARD_I2C_LATEINIT keeps the pins untouched until openbl_diag whoami.
	 * Do not call px4_platform_configure(): no MTD manifest for this board.
	 */
	init_result = px4_platform_init();

	if (init_result == 0) {
		/* Restore the whole parameter set saved on the LittleFS volume
		 * (a missing file simply leaves the compiled defaults). */
		param_load_default();
		param_control_autosave(true);
	}
}

int board_app_initialize(uintptr_t arg)
{
	(void)arg;

	static bool storage_started;

	if (!storage_started) {
		storage_started = true;
		openbl_storage_init();
	}

#ifdef OPENBL_WIFI_BOOT_INIT
#ifdef CONFIG_ESPRESSIF_WIFI
	/* WiFi station bring-up. The SSID/password are applied by rcS through
	 * wapi; SoftAP is not started because esp_wifi_start() in AP mode blocks
	 * inside the vendor library on this NuttX port (see the package README).
	 */
	static bool wlan_started;

	if (!wlan_started) {
		wlan_started = true;
		esp_wlan_sta_initialize();
		netlib_ifup("wlan0");

		struct in_addr sta_addr;
		struct in_addr sta_mask;
		inet_aton("192.168.0.200", &sta_addr);
		inet_aton("255.255.255.0", &sta_mask);
		netlib_set_ipv4addr("wlan0", &sta_addr);
		netlib_set_ipv4netmask("wlan0", &sta_mask);
	}
#endif
#endif
#ifdef CONFIG_ESP32S3_RT_TIMER
	/* Systimer unit 1 backend for esp_timer (used by PHY/Wi-Fi). Upstream NuttX
	 * boards initialise it in board bring-up; without it the first esp_timer
	 * start spins forever in rt_timer_getcounter() with interrupts disabled.
	 */
	static bool rt_timer_started;

	if (!rt_timer_started) {
		rt_timer_started = true;
		const int rv = esp32s3_rt_timer_init();

		if (rv < 0) {
			syslog(LOG_ERR, "Failed to initialize RT timer: %d\n", rv);
		}
	}
#endif

	/* Starting another NSH calls BOARDIOC_INIT again. HRT must own timer 0 once. */
	const int err = pthread_once(&init_once, start_px4);
	return err == 0 ? init_result : -err;
}
