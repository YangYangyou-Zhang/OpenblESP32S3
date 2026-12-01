#include "openbl_wifi_profile.h"

#include <errno.h>
#include <limits.h>
#include <string.h>

/* Wire format, independent of compiler padding. One slot occupies an entire
 * erase sector. The intent, payload and final commit use separate MTD blocks.
 */
enum {
	OW_VERSION = 1,
	OW_NET_BYTES = OW_SSID_MAX + 1 + OW_KEY_MAX + 1 + 8,
	OW_PAYLOAD_BYTES = 5 + 2 * OW_NET_BYTES,
	OW_INTENT_BLOCK = 0,
	OW_PAYLOAD_BLOCK = 1,
	OW_COMMIT_BLOCK = 2,
	OW_UPDATE = 1,
	OW_REVOKE = 2,
};

static const uint8_t intent_magic[8] = {'O', 'B', 'L', 'W', 'I', 'F', 'I', '1'};
static const uint8_t commit_magic[8] = {'O', 'B', 'L', 'W', 'O', 'K', '0', '1'};
static const uint8_t ap_default[4] = OW_AP_PEER_INIT;

/* Deliberately non-secret placeholders for STA. Mode defaults to OFF, so a
 * blank board never associates with them; real values are only entered at use
 * time. The AP factory defaults below are intentionally usable on the bench:
 * the AP mode is started by WIFI_AP_AUTO and the DHCP server gives the first
 * client 172.29.247.2.
 */
static const char default_ssid[] = "wifissid";
static const char default_key[] = "wifipassword";
static const char factory_ap_ssid[] = "openblesp32s3";
static const char factory_ap_key[] = "12345678";

enum slot_state { SLOT_BLANK, SLOT_STAGED, SLOT_COMMITTED };

struct slot_info {
	enum slot_state state;
	uint32_t generation;
	uint32_t kind;
};

void ow_clear(void *ptr, size_t len)
{
	volatile uint8_t *p = ptr;

	while (len-- != 0) {
		*p++ = 0;
	}
}

uint32_t ow_crc32(const void *data, size_t n)
{
	const uint8_t *p = data;
	uint32_t crc = UINT32_MAX;

	while (n-- != 0) {
		crc ^= *p++;

		for (unsigned bit = 0; bit < 8; ++bit) {
			crc = (crc >> 1) ^ ((crc & 1) ? UINT32_C(0xedb88320) : 0);
		}
	}

	return ~crc;
}

void ow_profile_defaults(struct ow_profile *p)
{
	memset(p, 0, sizeof(*p));
	memcpy(p->sta.ssid, default_ssid, sizeof(default_ssid));
	memcpy(p->sta.key, default_key, sizeof(default_key));
	memcpy(p->ap.ssid, factory_ap_ssid, sizeof(factory_ap_ssid));
	memcpy(p->ap.key, factory_ap_key, sizeof(factory_ap_key));
	p->sta.peer.local_port = p->ap.peer.local_port = 14556;
	p->sta.peer.remote_port = p->ap.peer.remote_port = 14550;
	memcpy(p->ap.peer.addr, ap_default, sizeof(ap_default));
}

int ow_peer_valid(const uint8_t ip[4])
{
	return ip[0] != 0 && ip[0] != 127 && ip[0] < 224;
}

int ow_peer_broadcast(const uint8_t ip[4])
{
	return ip[0] == 0 && ip[1] == 0 && ip[2] == 0 && ip[3] == 0;
}

void ow_profile_apply_link(struct ow_profile *p, const struct ow_link_params *link)
{
	p->mode = link->mode >= OW_OFF && link->mode <= OW_AP ? (enum ow_mode)link->mode : OW_OFF;
	struct ow_peer *peer = p->mode == OW_AP ? &p->ap.peer : &p->sta.peer;
	peer->local_port = link->local_port > 0 && link->local_port <= 65535
			   && link->local_port != 67 && link->local_port != 68 ? (uint16_t)link->local_port : 14556;
	peer->remote_port = link->remote_port > 0 && link->remote_port <= 65535
			    && link->remote_port != 67 && link->remote_port != 68 ? (uint16_t)link->remote_port : 14550;
	int valid = 1;

	for (unsigned i = 0; i < 4; ++i) {
		valid &= link->ip[i] >= 0 && link->ip[i] <= 255;
		peer->addr[i] = (uint8_t)link->ip[i];
	}

	if (!valid) {
		memset(peer->addr, 0, sizeof(peer->addr));
	}

	/* The AP sends to its single DHCP lease. A saved STA peer may be outside
	 * that subnet, so use the default lease unless an AP peer is configured. */
	if (p->mode == OW_AP
	    && (memcmp(peer->addr, ap_default, 3) != 0 || peer->addr[3] < 2 || peer->addr[3] > 254)) {
		memcpy(peer->addr, ap_default, sizeof(ap_default));
	}
}

static int all_bytes(const void *data, size_t n, uint8_t value)
{
	const uint8_t *p = data;

	while (n-- != 0) {
		if (*p++ != value) {
			return 0;
		}
	}

	return 1;
}

static int valid_text(const char *data, size_t cap, size_t min, int ascii_only)
{
	const char *end = memchr(data, 0, cap);

	if (!end || (end != data && (size_t)(end - data) < min)) {
		return 0;
	}

	for (const char *c = data; c < end; ++c) {
		const unsigned char v = (unsigned char)*c;

		if (v < 32 || v == 127 || (ascii_only && v > 126)) {
			return 0;
		}
	}

	return 1;
}

static int valid_network(const struct ow_network *net, int ap)
{
	const uint8_t *ip = net->peer.addr;

	return valid_text(net->ssid, sizeof(net->ssid), 1, 0)
	       && valid_text(net->key, sizeof(net->key), 8, 1)
	       && net->peer.local_port != 0 && net->peer.local_port != 67 && net->peer.local_port != 68
	       && net->peer.remote_port != 0 && net->peer.remote_port != 67 && net->peer.remote_port != 68
	       && (ow_peer_broadcast(ip) || (ap ? memcmp(ip, ap_default, 3) == 0 && ip[3] >= 2 && ip[3] <= 254
		   : ow_peer_valid(ip)));
}

int ow_network_ready(const struct ow_network *net)
{
	return net->ssid[0] && net->key[0] && (ow_peer_valid(net->peer.addr) || ow_peer_broadcast(net->peer.addr));
}

int ow_network_provisioned(const struct ow_network *net)
{
	return valid_text(net->ssid, sizeof(net->ssid), 1, 0) && net->ssid[0]
	       && valid_text(net->key, sizeof(net->key), 8, 1) && net->key[0]
	       && strcmp(net->ssid, default_ssid) != 0 && strcmp(net->key, default_key) != 0;
}

int ow_profile_validate(const struct ow_profile *p)
{
	if (!p || (p->mode != OW_OFF && p->mode != OW_STA && p->mode != OW_AP)
	    || !valid_network(&p->sta, 0) || !valid_network(&p->ap, 1)) {
		return -EINVAL;
	}

	if ((p->mode == OW_STA && !ow_network_ready(&p->sta))
	    || (p->mode == OW_AP && !ow_network_ready(&p->ap))) {
		return -EINVAL;
	}

	return 0;
}

static void put16(uint8_t *p, uint16_t value)
{
	p[0] = (uint8_t)value;
	p[1] = (uint8_t)(value >> 8);
}

static uint16_t get16(const uint8_t *p)
{
	return (uint16_t)(p[0] | (uint16_t)p[1] << 8);
}

static void put32(uint8_t *p, uint32_t value)
{
	put16(p, (uint16_t)value);
	put16(p + 2, (uint16_t)(value >> 16));
}

static uint32_t get32(const uint8_t *p)
{
	return get16(p) | (uint32_t)get16(p + 2) << 16;
}

static void encode_network(uint8_t *out, const struct ow_network *net)
{
	memcpy(out, net->ssid, strlen(net->ssid));
	out += sizeof(net->ssid);
	memcpy(out, net->key, strlen(net->key));
	out += sizeof(net->key);
	memcpy(out, net->peer.addr, 4);
	put16(out + 4, net->peer.local_port);
	put16(out + 6, net->peer.remote_port);
}

static int decode_network(struct ow_network *net, const uint8_t *in)
{
	memcpy(net->ssid, in, sizeof(net->ssid));
	in += sizeof(net->ssid);
	memcpy(net->key, in, sizeof(net->key));
	in += sizeof(net->key);
	const char *ssid_end = memchr(net->ssid, 0, sizeof(net->ssid));
	const char *key_end = memchr(net->key, 0, sizeof(net->key));

	if (!ssid_end || !all_bytes(ssid_end, sizeof(net->ssid) - (size_t)(ssid_end - net->ssid), 0)
	    || !key_end || !all_bytes(key_end, sizeof(net->key) - (size_t)(key_end - net->key), 0)) {
		return -EBADMSG;
	}

	memcpy(net->peer.addr, in, 4);
	net->peer.local_port = get16(in + 4);
	net->peer.remote_port = get16(in + 6);
	return 0;
}

static void encode_profile(uint8_t *out, size_t size, const struct ow_profile *p)
{
	memset(out, UINT8_MAX, size);
	memset(out, 0, OW_PAYLOAD_BYTES);
	put16(out, OW_VERSION);
	put16(out + 2, OW_PAYLOAD_BYTES);
	out[4] = (uint8_t)p->mode;
	encode_network(out + 5, &p->sta);
	encode_network(out + 5 + OW_NET_BYTES, &p->ap);
}

static int decode_profile(struct ow_profile *p, const uint8_t *in, size_t size)
{
	if (get16(in) != OW_VERSION || get16(in + 2) != OW_PAYLOAD_BYTES
	    || !all_bytes(in + OW_PAYLOAD_BYTES, size - OW_PAYLOAD_BYTES, UINT8_MAX)) {
		return -EBADMSG;
	}

	p->mode = (enum ow_mode)in[4];

	if (decode_network(&p->sta, in + 5) != 0 || decode_network(&p->ap, in + 5 + OW_NET_BYTES) != 0
	    || ow_profile_validate(p) != 0) {
		return -EBADMSG;
	}

	return 0;
}

static void tag(uint8_t *data, size_t size, const uint8_t magic[8], uint32_t generation,
		uint32_t kind, uint32_t payload_crc)
{
	memset(data, UINT8_MAX, size);
	memcpy(data, magic, 8);
	put32(data + 8, generation);
	put32(data + 12, kind);
	put32(data + 16, payload_crc);
	put32(data + 20, ow_crc32(data, 20));
}

static int valid_tag(const uint8_t *data, size_t size, const uint8_t magic[8])
{
	return memcmp(data, magic, 8) == 0 && get32(data + 20) == ow_crc32(data, 20)
	       && all_bytes(data + 24, size - 24, UINT8_MAX);
}

static int sane_store(const struct ow_store *s)
{
	return s && s->read && s->block_size >= OW_PAYLOAD_BYTES && s->block_size <= OW_BLOCK_MAX
	       && OW_ERASE_SIZE % s->block_size == 0 && 3 * s->block_size <= OW_ERASE_SIZE;
}

static int inspect(const struct ow_store *s, unsigned slot, struct slot_info *info, struct ow_profile *p)
{
	uint8_t intent[OW_BLOCK_MAX], data[OW_BLOCK_MAX], other[OW_BLOCK_MAX];
	const size_t size = s->block_size;
	int ret = s->read(s->ctx, slot, OW_INTENT_BLOCK, intent);

	if (ret != 0 || (ret = s->read(s->ctx, slot, OW_PAYLOAD_BLOCK, data)) != 0) {
		goto done;
	}

	for (unsigned block = OW_COMMIT_BLOCK + 1; block < OW_ERASE_SIZE / size; ++block) {
		ret = s->read(s->ctx, slot, block, other);

		if (ret != 0 || !all_bytes(other, size, UINT8_MAX)) {
			ret = ret != 0 ? ret : -EBADMSG;
			goto done;
		}
	}

	ret = s->read(s->ctx, slot, OW_COMMIT_BLOCK, other);

	if (ret != 0) {
		goto done;
	}

	if (all_bytes(intent, size, UINT8_MAX) && all_bytes(data, size, UINT8_MAX)
	    && all_bytes(other, size, UINT8_MAX)) {
		info->state = SLOT_BLANK;
		goto done;
	}

	info->generation = get32(intent + 8);
	info->kind = get32(intent + 12);

	if (!valid_tag(intent, size, intent_magic) || info->generation == 0
	    || (info->kind != OW_UPDATE && info->kind != OW_REVOKE) || get32(intent + 16) != 0) {
		ret = -EBADMSG;
		goto done;
	}

	if (all_bytes(other, size, UINT8_MAX)) {
		info->state = SLOT_STAGED;
		goto done;
	}

	if (!valid_tag(other, size, commit_magic) || get32(other + 8) != info->generation
	    || get32(other + 12) != info->kind || get32(other + 16) != ow_crc32(data, size)) {
		ret = -EBADMSG;
		goto done;
	}

	ret = decode_profile(p, data, size);

	if (ret == 0 && info->kind == OW_REVOKE
	    && (p->mode != OW_OFF || p->sta.ssid[0] || p->sta.key[0] || p->ap.ssid[0] || p->ap.key[0])) {
		ret = -EBADMSG;
	}

	if (ret == 0) {
		info->state = SLOT_COMMITTED;
	}

done:
	ow_clear(data, sizeof(data));
	return ret;
}

/* Identify the active slot and an optional interrupted next update. Any
 * ambiguous generation or unrecognized sector leaves the radio OFF.
 */
static int read_pair(const struct ow_store *s, struct slot_info info[2], struct ow_profile *p,
		     int *active, int *staged)
{
	struct ow_profile slots[2] = {0};
	int ret = 0;
	*active = *staged = -1;

	for (int i = 0; i < 2; ++i) {
		ret = inspect(s, (unsigned)i, &info[i], &slots[i]);

		if (ret != 0) {
			goto out;
		}

		if (info[i].state == SLOT_COMMITTED) {
			if (*active < 0 || info[i].generation > info[*active].generation) {
				*active = i;
			}

		} else if (info[i].state == SLOT_STAGED) {
			if (*staged >= 0) {
				ret = -EBADMSG;
				goto out;
			}

			*staged = i;
		}
	}

	if (*active >= 0 && info[1 - *active].state == SLOT_COMMITTED
	    && info[*active].generation - info[1 - *active].generation != 1) {
		ret = -EBADMSG;
		goto out;
	}

	if (*staged >= 0) {
		const uint32_t prev = *active < 0 ? 0 : info[*active].generation;

		if (prev == UINT32_MAX || info[*staged].generation != prev + 1) {
			ret = -EBADMSG;
			goto out;
		}
	}

	if (p && *active >= 0 && (*staged < 0 || info[*staged].kind != OW_REVOKE)) {
		*p = slots[*active];
	}

out:
	ow_clear(slots, sizeof(slots));
	return ret;
}

int ow_store_load(const struct ow_store *s, struct ow_profile *p)
{
	return ow_store_load_ex(s, p, NULL);
}

int ow_store_load_ex(const struct ow_store *s, struct ow_profile *p, int *committed)
{
	if (committed) {
		*committed = 0;
	}

	if (!p) {
		return -EINVAL;
	}

	ow_profile_defaults(p);

	if (!sane_store(s)) {
		return -EINVAL;
	}

	struct slot_info info[2] = {0};
	int active, staged;
	const int rc = read_pair(s, info, p, &active, &staged);

	if (rc == 0 && committed && active >= 0 && info[active].kind == OW_UPDATE
	    && (staged < 0 || info[staged].kind != OW_REVOKE)) {
		*committed = 1;
	}

	return rc;
}

static int program_verified(const struct ow_store *s, unsigned slot, unsigned block, const uint8_t *data)
{
	uint8_t check[OW_BLOCK_MAX];
	int ret = s->program(s->ctx, slot, block, data);

	if (ret == 0) {
		ret = s->read(s->ctx, slot, block, check);

		if (ret == 0 && memcmp(data, check, s->block_size) != 0) {
			ret = -EIO;
		}
	}

	ow_clear(check, sizeof(check));
	return ret;
}

static int erase_verified(const struct ow_store *s, unsigned slot)
{
	uint8_t check[OW_BLOCK_MAX];
	int ret = s->erase(s->ctx, slot);

	for (unsigned block = 0; ret == 0 && block < OW_ERASE_SIZE / s->block_size; ++block) {
		ret = s->read(s->ctx, slot, block, check);

		if (ret == 0 && !all_bytes(check, s->block_size, UINT8_MAX)) {
			ret = -EIO;
		}
	}

	ow_clear(check, sizeof(check));
	return ret;
}

static int update(const struct ow_store *s, const struct ow_profile *p, uint32_t kind)
{
	if (!sane_store(s) || !s->erase || !s->program || ow_profile_validate(p) != 0) {
		return -EINVAL;
	}

	struct slot_info info[2] = {0};
	int active, staged;
	int ret = read_pair(s, info, NULL, &active, &staged);

	if (ret != 0) {
		return ret;
	}

	if (staged >= 0 && info[staged].kind == OW_REVOKE && kind != OW_REVOKE) {
		return -EBUSY;
	}

	/* Acknowledge forget only after the prior credential-bearing slot is gone.
	 * On retry, keep an already committed tombstone in place.
	 */
	if (kind == OW_REVOKE && active >= 0 && info[active].kind == OW_REVOKE) {
		return info[1 - active].state == SLOT_BLANK ? 0 : erase_verified(s, (unsigned)(1 - active));
	}

	const uint32_t prev = active < 0 ? 0 : info[active].generation;

	if (prev == UINT32_MAX) {
		return -EOVERFLOW;
	}

	const unsigned slot = (unsigned)(staged >= 0 ? staged : active < 0 ? 0 : 1 - active);
	const int resume_revoke = staged >= 0 && info[staged].kind == OW_REVOKE;

	/* Never erase a durable revocation intent on retry: even a second power
	 * cut must not revive the earlier enabled configuration. Its payload is
	 * deterministic and can only need more of the same NOR 1-to-0 writes.
	 */
	if (!resume_revoke && info[slot].state != SLOT_BLANK && (ret = erase_verified(s, slot)) != 0) {
		return ret;
	}

	uint8_t block[OW_BLOCK_MAX];
	const size_t size = s->block_size;

	if (!resume_revoke) {
		tag(block, size, intent_magic, prev + 1, kind, 0);
		ret = program_verified(s, slot, OW_INTENT_BLOCK, block);
	}

	if (ret == 0) {
		encode_profile(block, size, p);
		const uint32_t crc = ow_crc32(block, size);
		ret = program_verified(s, slot, OW_PAYLOAD_BLOCK, block);
		ow_clear(block, sizeof(block));

		if (ret == 0) {
			tag(block, size, commit_magic, prev + 1, kind, crc);
			ret = program_verified(s, slot, OW_COMMIT_BLOCK, block);
		}
	}

	if (ret == 0) {
		int current, next;
		ret = read_pair(s, info, NULL, &current, &next);

		if (ret == 0 && (current != (int)slot || next >= 0)) {
			ret = -EIO;
		}
	}

	if (ret == 0 && kind == OW_REVOKE && active >= 0) {
		ret = erase_verified(s, (unsigned)active);
	}

	return ret;
}

int ow_store_save(const struct ow_store *s, const struct ow_profile *p)
{
	return update(s, p, OW_UPDATE);
}

int ow_store_forget(const struct ow_store *s)
{
	/* A tombstone must not carry credentials or default placeholders; the
	 * decoder rejects a committed revocation with any SSID or key bytes.
	 */
	struct ow_profile p;
	ow_profile_defaults(&p);
	p.mode = OW_OFF;
	memset(p.sta.ssid, 0, sizeof(p.sta.ssid));
	memset(p.sta.key, 0, sizeof(p.sta.key));
	memset(p.ap.ssid, 0, sizeof(p.ap.ssid));
	memset(p.ap.key, 0, sizeof(p.ap.key));
	memset(p.sta.peer.addr, 0, sizeof(p.sta.peer.addr));
	return update(s, &p, OW_REVOKE);
}
