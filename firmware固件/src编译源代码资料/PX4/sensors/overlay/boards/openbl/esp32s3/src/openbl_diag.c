/* SPDX-License-Identifier: BSD-3-Clause */
#include <board_config.h>
#include <drivers/drv_hrt.h>
#ifdef CONFIG_ESP32S3_SPIRAM
#include <esp32s3_psram.h>
#include <esp32s3_spiram.h>
#endif
#include <inttypes.h>
#include <malloc.h>
#include <nuttx/i2c/i2c_master.h>
#include <nuttx/mm/mm.h>
#include <stdio.h>
#include <string.h>

/* Not a sensor driver: no scans, retries, general calls or sensor register
 * writes. msg[0] selects the WHO_AM_I register; msg[1] reads its single byte.
 * The pinned esp32s3 I2C driver returns zero on success or a negative errno.
 */
static int read_whoami(void)
{
	struct i2c_master_s *bus = px4_i2cbus_initialize(OPENBL_DIAG_I2C_BUS);

	if (bus == NULL) {
		printf("I2C0 unavailable (SDA11/SCL10)\n");
		return 1;
	}

	uint8_t reg = 0x75;
	uint8_t value = 0;
	struct i2c_msg_s msg[2] = {
		{ .frequency = 100000, .addr = 0x68, .flags = I2C_M_NOSTOP, .buffer = &reg, .length = 1 },
		{ .frequency = 100000, .addr = 0x68, .flags = I2C_M_READ, .buffer = &value, .length = 1 },
	};
	const int transfer = I2C_TRANSFER(bus, msg, 2);
	const int release = px4_i2cbus_uninitialize(bus);

	if (transfer != 0 || release != 0) {
		printf("WHO_AM_I failed: transfer=%d release=%d\n", transfer, release);
		return 1;
	}

	printf("I2C0 100 kHz SDA11/SCL10 addr=0x68 reg=0x75 WHO_AM_I=0x%02x\n", (unsigned)value);
	return 0;
}

/* Read-only memory inventory: the arena covers every region added to the
 * system heap, so it only exceeds the internal-SRAM figure when PSRAM was
 * detected and joined to the common heap at boot.
 */
static void print_mallinfo(const char *tag, struct mallinfo info)
{
	printf("%s heap arena=%d used=%d free=%d bytes\n", tag, info.arena, info.uordblks, info.fordblks);
}

static int print_heap(void)
{
#ifdef CONFIG_ESP32S3_SPIRAM
	uint32_t psram_physical = 0;
	const int psram_ret = psram_get_physical_size(&psram_physical);
	const size_t spiram_size = esp_spiram_get_size();
#endif

#ifdef CONFIG_MM_KERNEL_HEAP
	print_mallinfo("kernel", kmm_mallinfo());
#endif
	print_mallinfo("user", mallinfo());
#ifdef CONFIG_ESP32S3_SPIRAM
	printf("PSRAM physical=%u available=%u bytes%s\n", (unsigned)psram_physical,
	       (unsigned)spiram_size, psram_ret == 0 ? "" : " (query failed)");
#else
	printf("PSRAM not compiled in\n");
#endif
	return 0;
}

__EXPORT int openbl_diag_main(int argc, char *argv[]);

int openbl_diag_main(int argc, char *argv[])
{
	if (argc == 2 && strcmp(argv[1], "whoami") == 0) {
		return read_whoami();
	}

	if (argc == 2 && strcmp(argv[1], "heap") == 0) {
		return print_heap();
	}

	if (argc == 2 && strcmp(argv[1], "time") == 0) {
		const hrt_abstime start = hrt_absolute_time();

		if (px4_usleep(20000) != 0) {
			printf("HRT sample interrupted\n");
			return 1;
		}

		const hrt_abstime end = hrt_absolute_time();

		if (end <= start) {
			printf("HRT did not advance\n");
			return 1;
		}

		printf("PX4 HRT: %" PRIu64 " us (+%" PRIu64 " us across a 20 ms sleep)\n", end, end - start);
		return 0;
	}

	printf("Usage: openbl_diag {time|whoami|heap}\n");
	return 1;
}
