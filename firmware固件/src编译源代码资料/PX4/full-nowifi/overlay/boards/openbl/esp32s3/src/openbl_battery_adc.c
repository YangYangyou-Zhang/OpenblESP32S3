#include "openbl_battery_adc.h"

#include <nuttx/analog/adc.h>
#include <nuttx/analog/ioctl.h>
#include <nuttx/mutex.h>
#include <nuttx/spinlock.h>

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <common/espressif/esp_adc.h>

/* Board battery sense: GPIO2 is ADC1 channel 1 with an 11:1 divider from the
 * ArduPilot hwdef. ADC1 is used because ADC2 shares the WiFi radio. The pinned
 * driver expects each entry as channel + 1 and counts non-zero entries.
 */
static const uint8_t channel_list[10] = {2};

/* The pinned ESP HAL calibration object declares this lock extern under
 * NuttX, while its ESP32-S3 port only defines a file-static copy. Supply the
 * global it expects; it guards the self-calibration critical section.
 */
spinlock_t rtc_spinlock = SP_UNLOCKED;

static mutex_t g_lock = NXMUTEX_INITIALIZER;
static bool g_registered;
static struct openbl_battery_diag_s g_diag;

/* Register the ADC device exactly once for the life of the image. */
static int ensure_registered(void)
{
	if (g_registered) {
		return 0;
	}

	struct adc_dev_s *dev = esp_adc_initialize(1, channel_list);

	if (dev == NULL) {
		return -ENODEV;
	}

	const int rr = adc_register("/dev/adc0", dev);

	if (rr < 0 && rr != -EEXIST) {
		return -EIO;
	}

	g_registered = true;
	return 0;
}

int openbl_battery_adc_init(void)
{
	if (nxmutex_lock(&g_lock) < 0) {
		return -EIO;
	}

	const int rc = ensure_registered();
	nxmutex_unlock(&g_lock);
	return rc;
}

uint32_t openbl_battery_adc_mv(void)
{
	struct openbl_battery_diag_s d = {0};
	uint32_t mv = UINT32_MAX;

	d.init = openbl_battery_adc_init();

	if (d.init != 0) {
		if (nxmutex_lock(&g_lock) == 0) {
			g_diag = d;
			nxmutex_unlock(&g_lock);
		}

		return UINT32_MAX;
	}

	if (nxmutex_lock(&g_lock) < 0) {
		return UINT32_MAX;
	}

	/* File descriptors belong to the calling task, and each console command
	 * runs as its own builtin task, so hold the device only for this sample.
	 */
	const int fd = open("/dev/adc0", O_RDONLY | O_NONBLOCK);
	d.open_result = fd;
	d.read_errno = fd < 0 ? errno : 0;

	if (fd >= 0) {
		struct adc_msg_s msg;

		/* Discard samples left by earlier attempts before triggering. */
		for (unsigned i = 0; i < 8; ++i) {
			if (read(fd, &msg, sizeof(msg)) != (ssize_t)sizeof(msg)) {
				break;
			}
		}

		/* The pinned one-shot conversion is synchronous inside this ioctl. */
		for (unsigned attempt = 0; attempt < 3 && mv == UINT32_MAX; ++attempt) {
			d.trigger = ioctl(fd, ANIOC_TRIGGER, 0);
			errno = 0;
			const ssize_t n = read(fd, &msg, sizeof(msg));
			d.read_result = (int)n;
			d.read_errno = n < 0 ? errno : 0;

			if (n == (ssize_t)sizeof(msg)) {
				d.channel = msg.am_channel;
				d.data = msg.am_data;

				if (msg.am_data >= 0) {
					mv = (uint32_t)msg.am_data;
				}
			}

			if (mv == UINT32_MAX) {
				usleep(2000);
			}
		}

		close(fd);
	}

	g_diag = d;
	nxmutex_unlock(&g_lock);
	return mv;
}

void openbl_battery_adc_diag(struct openbl_battery_diag_s *out)
{
	if (out == NULL) {
		return;
	}

	if (nxmutex_lock(&g_lock) == 0) {
		*out = g_diag;
		nxmutex_unlock(&g_lock);

	} else {
		*out = (struct openbl_battery_diag_s){0};
	}
}
