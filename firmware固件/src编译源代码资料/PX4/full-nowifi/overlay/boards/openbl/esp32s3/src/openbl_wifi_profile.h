#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OW_SSID_MAX 32
#define OW_KEY_MAX 63
#define OW_BLOCK_MAX 512
#define OW_ERASE_SIZE 4096

#define OW_AP_ADDR_INIT { 172, 29, 247, 1 }
#define OW_AP_PEER_INIT { 172, 29, 247, 2 }

enum ow_mode {
	OW_OFF,
	OW_STA,
	OW_AP,
};

struct ow_peer {
	uint8_t addr[4];
	uint16_t local_port;
	uint16_t remote_port;
};

struct ow_network {
	char ssid[OW_SSID_MAX + 1];
	char key[OW_KEY_MAX + 1];
	struct ow_peer peer;
};

struct ow_profile {
	enum ow_mode mode;
	struct ow_network sta;
	struct ow_network ap;
};

/* PX4 numeric parameters, deliberately separate from the credential record. */
struct ow_link_params {
	int32_t mode;
	int32_t local_port;
	int32_t remote_port;
	int32_t ip[4];
};

/* All callbacks return zero on success. A block is one MTD program unit;
 * a slot is one erase sector. There is no write/erase during load().
 */
struct ow_store {
	void *ctx;
	size_t block_size;
	int (*read)(void *ctx, unsigned slot, unsigned block, void *data);
	int (*program)(void *ctx, unsigned slot, unsigned block, const void *data);
	int (*erase)(void *ctx, unsigned slot);
};

void ow_clear(void *ptr, size_t len);
void ow_profile_defaults(struct ow_profile *p);
int ow_profile_validate(const struct ow_profile *p);
int ow_peer_valid(const uint8_t ip[4]);
int ow_peer_broadcast(const uint8_t ip[4]);
int ow_network_ready(const struct ow_network *net);
int ow_network_provisioned(const struct ow_network *net);
void ow_profile_apply_link(struct ow_profile *p, const struct ow_link_params *link);
uint32_t ow_crc32(const void *data, size_t n);

/* Returns 0 (valid committed record or clean uninitialized store), or negative
 * errno. On any error p contains OFF defaults. save() never replaces a slot
 * with an unrecognized layout. forget() commits OFF before retiring old data.
 */
int ow_store_load(const struct ow_store *store, struct ow_profile *p);
/* committed is true only for a usable UPDATE, not blank/revoked/staged revoke. */
int ow_store_load_ex(const struct ow_store *store, struct ow_profile *p, int *committed);
int ow_store_save(const struct ow_store *store, const struct ow_profile *p);
int ow_store_forget(const struct ow_store *store);

#ifdef __cplusplus
}
#endif
