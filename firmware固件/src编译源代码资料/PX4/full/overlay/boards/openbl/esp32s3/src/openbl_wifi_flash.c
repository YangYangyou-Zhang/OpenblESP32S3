#include "openbl_wifi_flash.h"

#include <esp32s3_spiflash.h>
#include <esp32s3_spiflash_mtd.h>
#include <nuttx/mtd/mtd.h>
#include <errno.h>
#include <pthread.h>

/* Exact 16 MiB bench partition layout. The proposed slice is inside storage,
 * never inside the flight-parameter volume. Write support is opt-in per build.
 */
#define OW_FLASH_SIZE UINT32_C(0x1000000)
#define OW_SLOT_OFFSET UINT32_C(0xffe000)
#define OW_TABLE_OFFSET UINT32_C(0x8000)
#define OW_TABLE_BYTES UINT32_C(0xc00)
#define OW_MTD_BLOCK 256

/* partition-table-16m.bin: five 32-byte entries and their MD5 record;
 * the rest of its 3072-byte image is erased padding.
 */
static const uint8_t expected_table[] = {
	0xaa, 0x50, 0x01, 0x02, 0x00, 0x90, 0x00, 0x00,
	0x00, 0x60, 0x00, 0x00, 0x6e, 0x76, 0x73, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xaa, 0x50, 0x01, 0x01, 0x00, 0xf0, 0x00, 0x00,
	0x00, 0x10, 0x00, 0x00, 0x70, 0x68, 0x79, 0x5f,
	0x69, 0x6e, 0x69, 0x74, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xaa, 0x50, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
	0x00, 0x00, 0x40, 0x00, 0x66, 0x61, 0x63, 0x74,
	0x6f, 0x72, 0x79, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xaa, 0x50, 0x01, 0x40, 0x00, 0x00, 0x41, 0x00,
	0x00, 0x00, 0x04, 0x00, 0x70, 0x61, 0x72, 0x61,
	0x6d, 0x73, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xaa, 0x50, 0x01, 0x41, 0x00, 0x00, 0x45, 0x00,
	0x00, 0x00, 0xbb, 0x00, 0x73, 0x74, 0x6f, 0x72,
	0x61, 0x67, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xeb, 0xeb, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xd9, 0x88, 0x11, 0x06, 0xd8, 0x29, 0x8c, 0x6d,
	0xf3, 0x0a, 0x5c, 0x5b, 0x98, 0xaf, 0xcd, 0x40,
};

#ifndef OPENBL_WIFI_PROVISIONING
# define OPENBL_WIFI_PROVISIONING 0
#endif

_Static_assert(OW_SLOT_OFFSET >= UINT32_C(0x450000), "outside reserved storage");
_Static_assert(OW_SLOT_OFFSET + 2 * OW_ERASE_SIZE == OW_FLASH_SIZE, "unexpected config slice");

static pthread_once_t g_init = PTHREAD_ONCE_INIT;
static struct mtd_dev_s *g_slice;
static int g_result = -ENODEV;

static void init_slice(void)
{
	g_result = ow_board_spiflash_rc();

	if (g_result < 0) {
		return;
	}

	struct mtd_dev_s *raw = esp32s3_spiflash_mtd();
	struct mtd_geometry_s geometry;

	if (!raw || MTD_IOCTL(raw, MTDIOC_GEOMETRY, (unsigned long)&geometry) != 0
	    || geometry.erasesize != OW_ERASE_SIZE || geometry.blocksize != OW_MTD_BLOCK
	    || geometry.neraseblocks != OW_FLASH_SIZE / OW_ERASE_SIZE) {
		g_result = -EINVAL;
		return;
	}

	if (esp32s3_flash_encryption_enabled()) {
		/* This bench backend is for the existing unencrypted layout only. */
		g_result = -ENOTSUP;
		return;
	}

	/* Refuse any different partition table, even on another 16 MiB board. */
	uint8_t table[OW_MTD_BLOCK];
	for (unsigned offset = 0; offset < OW_TABLE_BYTES; offset += sizeof(table)) {
		const ssize_t n = MTD_READ(raw, OW_TABLE_OFFSET + offset, sizeof(table), table);

		if (n != (ssize_t)sizeof(table)) {
			g_result = n < 0 ? (int)n : -EIO;
			return;
		}

		for (unsigned i = 0; i < sizeof(table); ++i) {
			const unsigned j = offset + i;

			if (table[i] != (j < sizeof(expected_table) ? expected_table[j] : 0xff)) {
				g_result = -EBADMSG;
				return;
			}
		}
	}

	g_slice = esp32s3_spiflash_alloc_mtdpart(OW_SLOT_OFFSET, 2 * OW_ERASE_SIZE, false);

	if (!g_slice || MTD_IOCTL(g_slice, MTDIOC_GEOMETRY, (unsigned long)&geometry) != 0
	    || geometry.erasesize != OW_ERASE_SIZE || geometry.blocksize != OW_MTD_BLOCK
	    || geometry.neraseblocks != 2) {
		g_slice = NULL;
		g_result = -ENODEV;
		return;
	}

	g_result = 0;
}

static int read_block(void *ctx, unsigned slot, unsigned block, void *buf)
{
	struct mtd_dev_s *dev = ctx;

	if (slot >= 2 || block >= OW_ERASE_SIZE / OW_MTD_BLOCK) {
		return -EINVAL;
	}

	const off_t page = slot * (OW_ERASE_SIZE / OW_MTD_BLOCK) + block;
	const ssize_t ret = MTD_BREAD(dev, page, 1, buf);
	return ret == 1 ? 0 : ret < 0 ? (int)ret : -EIO;
}

#if OPENBL_WIFI_PROVISIONING
static int write_block(void *ctx, unsigned slot, unsigned block, const void *buf)
{
	struct mtd_dev_s *dev = ctx;

	if (slot >= 2 || block >= 3) {
		return -EINVAL;
	}

	const off_t page = slot * (OW_ERASE_SIZE / OW_MTD_BLOCK) + block;
	const ssize_t ret = MTD_BWRITE(dev, page, 1, buf);
	return ret == 1 ? 0 : ret < 0 ? (int)ret : -EIO;
}

static int erase_slot(void *ctx, unsigned slot)
{
	struct mtd_dev_s *dev = ctx;

	if (slot >= 2) {
		return -EINVAL;
	}

	const int ret = MTD_ERASE(dev, slot, 1);
	return ret < 0 ? ret : 0;
}
#endif

int ow_board_store(struct ow_store *store)
{
	const int rc = pthread_once(&g_init, init_slice);

	if (rc != 0 || g_result != 0) {
		return rc != 0 ? -rc : g_result;
	}

	*store = (struct ow_store) {
		.ctx = g_slice,
		.block_size = OW_MTD_BLOCK,
		.read = read_block,
#if OPENBL_WIFI_PROVISIONING
		.program = write_block,
		.erase = erase_slot,
#endif
	};
	return 0;
}

int ow_board_store_writable(void)
{
	return OPENBL_WIFI_PROVISIONING;
}
