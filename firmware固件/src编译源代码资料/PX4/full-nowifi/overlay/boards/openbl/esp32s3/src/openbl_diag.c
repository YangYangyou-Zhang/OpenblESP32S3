/* SPDX-License-Identifier: BSD-3-Clause */
#include <board_config.h>
#include <drivers/drv_hrt.h>
#include <lib/parameters/param.h>
#ifdef CONFIG_ESP32S3_SPIRAM
#include <esp32s3_psram.h>
#include <esp32s3_spiram.h>
#endif
#include <inttypes.h>
#include <malloc.h>
#include <nuttx/i2c/i2c_master.h>
#include <nuttx/mm/mm.h>
#include <nuttx/sched.h>
#include <stdio.h>
#include <stdbool.h>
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

#ifdef CONFIG_XTENSA_IMEM_USE_SEPARATE_HEAP
extern struct mallinfo xtensa_imm_mallinfo(void);
#endif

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
#ifdef CONFIG_XTENSA_IMEM_USE_SEPARATE_HEAP
	print_mallinfo("internal", xtensa_imm_mallinfo());
#endif
#ifdef CONFIG_ESP32S3_SPIRAM
	printf("PSRAM physical=%u available=%u bytes%s\n", (unsigned)psram_physical,
	       (unsigned)spiram_size, psram_ret == 0 ? "" : " (query failed)");
#else
	printf("PSRAM not compiled in\n");
#endif
	return 0;
}

#ifndef CONFIG_FS_PROCFS_MAX_TASKS
#  define CONFIG_FS_PROCFS_MAX_TASKS 64
#endif

/* Mirror of px4_platform/cpuload.h struct system_load_s (C++-only data
 * members) so this C command can dump the load slots directly.
 */
struct openbl_sysload_taskinfo
{
  uint64_t total_runtime;
  uint64_t curr_start_time;
  struct tcb_s *tcb;
  bool valid;
};

struct openbl_sysload
{
  uint64_t start_time;
  struct openbl_sysload_taskinfo tasks[CONFIG_FS_PROCFS_MAX_TASKS];
  int total_count;
  int running_count;
  bool initialized;
};

extern struct openbl_sysload system_load;

#ifdef CONFIG_SMP
extern uint64_t g_openbl_idle_acc[CONFIG_SMP_NCPUS];
extern uint32_t g_openbl_idle_resume[CONFIG_SMP_NCPUS];
extern uint32_t g_openbl_idle_suspend[CONFIG_SMP_NCPUS];
#endif

static int print_cpu(void)
{
  printf("initialized=%d total_count=%d start=%llu\n",
         (int)system_load.initialized, system_load.total_count,
         (unsigned long long)system_load.start_time);

  for (int i = 0; i < 8; i++)
    {
      const struct openbl_sysload_taskinfo *t = &system_load.tasks[i];

      printf("[%d] valid=%d pid=%d total=%llu curr=%llu\n", i, (int)t->valid,
             t->tcb != NULL ? (int)t->tcb->pid : -1,
             (unsigned long long)t->total_runtime,
             (unsigned long long)t->curr_start_time);
    }

#ifdef CONFIG_SMP
  for (int c = 0; c < CONFIG_SMP_NCPUS; c++)
    {
      printf("idle cpu%d acc=%llu resume=%u suspend=%u\n", c,
             (unsigned long long)g_openbl_idle_acc[c],
             (unsigned)g_openbl_idle_resume[c],
             (unsigned)g_openbl_idle_suspend[c]);
    }
#endif

  return 0;
}

static void mark_param_used(void *arg, param_t param)
{
	param_set_used(param);
	++*(unsigned *)arg;
}

/* A GCS only receives parameters that some module has read or written. On this
 * bench image the flight modules do not touch every compiled parameter, so mark
 * the whole table used once at boot to let QGroundControl show and edit all of
 * them. The parameter store itself is unaffected.
 */
static int mark_all_params_used(void)
{
	unsigned marked = 0;
	param_foreach(mark_param_used, &marked, false, false);
	printf("Parameters marked used: %u (table %u, used %u)\n", marked, param_count(), param_count_used());
	return 0;
}

__EXPORT int openbl_diag_main(int argc, char *argv[]);

int openbl_diag_main(int argc, char *argv[])
{
	if (argc == 2 && strcmp(argv[1], "whoami") == 0) {
		return read_whoami();
	}

	if (argc == 2 && strcmp(argv[1], "cpu") == 0) {
		return print_cpu();
	}

	if (argc == 2 && strcmp(argv[1], "heap") == 0) {
		return print_heap();
	}

	if (argc == 2 && strcmp(argv[1], "params-used-all") == 0) {
		return mark_all_params_used();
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

	printf("Usage: openbl_diag {time|whoami|heap|cpu|params-used-all}\n");
	return 1;
}
