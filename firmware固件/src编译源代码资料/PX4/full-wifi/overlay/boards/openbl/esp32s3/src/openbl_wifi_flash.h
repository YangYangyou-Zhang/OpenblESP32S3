#pragma once

#include "openbl_wifi_profile.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Opens only the verified two-sector slice. It is not exposed as a device. */
int ow_board_store(struct ow_store *store);
int ow_board_store_writable(void);
int ow_board_wifi_ready(void);
int ow_board_spiflash_rc(void);

#ifdef __cplusplus
}
#endif
