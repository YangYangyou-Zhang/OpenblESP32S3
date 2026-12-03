#include "openbl_wifi_net.hpp"
#include "openbl_wifi_flash.h"
#include <modules/mavlink/mavlink_main.h>

#include <arpa/inet.h>
#include <drivers/drv_hrt.h>
#include <espressif/esp_wlan.h>
#include <net/if.h>
#include <netutils/dhcpc.h>
#include <netutils/dhcpd.h>
#include <netutils/netlib.h>
#include <px4_platform_common/atomic.h>
#include <px4_platform_common/tasks.h>
#include <px4_platform_common/time.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

extern "C" {
int esp_wifi_sta_read_mac(uint8_t *mac);
int esp_wifi_softap_read_mac(uint8_t *mac);
int openbl_wifi_sta_associate(const char *ssid, const char *key);
int openbl_wifi_sta_associated(const char *ssid);
int openbl_wifi_ap_prepare(const char *ssid, const char *key);
void openbl_wifi_ap_clear_pending(void);
int openbl_wlan_manage_ap_recovery(void);
bool openbl_wlan_ap_tx_timed_out(void);
unsigned int openbl_wlan_ap_tx_timeouts(void);
int openbl_wifi_dhcp_ready(void);
int mavlink_main(int argc, char *argv[]);
}

namespace
{
constexpr const char *StaIf = "wlan0";
constexpr const char *ApIf = "wlan1";
constexpr uint64_t AssocTimeout = 10000000;
constexpr uint64_t RetryDelay = 2000000;
constexpr unsigned Attempts = 3;
constexpr uint32_t TickUs = 25000;
constexpr uint8_t ApAddress[4] = OW_AP_ADDR_INIT;

enum class State : unsigned { Off, Starting, Associating, Dhcp, StaUp, ApUp, Retry, Failed };

px4::atomic<State> state{State::Off};
px4::atomic<int> last_error{0};
px4::atomic<bool> running{false};
px4::atomic<bool> halt{false};
bool sta_registered{};
bool ap_registered{};
ow_profile pending{};

in_addr_t addr(const uint8_t ip[4])
{
	in_addr_t a;
	memcpy(&a, ip, sizeof(a));
	return a;
}

int normalized(int rv)
{
	return rv == -1 ? -(errno ? errno : EIO) : rv < 0 ? rv : 0;
}

bool wait_interruptible(uint64_t end)
{
	while (hrt_absolute_time() < end && !halt.load()) {
		px4_usleep(TickUs);
	}

	return !halt.load();
}

int clear_ipv4(const char *iface)
{
	const in_addr none{};
	const int ret = netlib_set_dripv4addr(iface, &none);
	const int ret2 = netlib_set_ipv4netmask(iface, &none);
	const int ret3 = netlib_set_ipv4addr(iface, &none);
	return ret < 0 || ret2 < 0 || ret3 < 0 ? -EIO : 0;
}

bool iface_up(const char *name)
{
	const int fd = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);

	if (fd < 0) {
		return false;
	}

	ifreq req{};
	strlcpy(req.ifr_name, name, sizeof(req.ifr_name));
	const bool up = ioctl(fd, SIOCGIFFLAGS, (unsigned long)&req) == 0 && (req.ifr_flags & IFF_UP) != 0;
	::close(fd);
	return up;
}

int register_interfaces(ow_mode mode)
{
	// The stock network registry numbers devices by registration order, not by
	// the internal hardware index. Register STA first even when it stays down.
	if (!sta_registered) {
		const int rc = esp_wlan_sta_initialize();

		if (rc < 0) {
			return rc;
		}

		sta_registered = true;
	}

	if (mode == OW_AP && !ap_registered) {
		const int rc = esp_wlan_softap_initialize();

		if (rc < 0) {
			return rc;
		}

		ap_registered = true;
	}

	// Reject a foreign or differently named interface before operating on it.
	uint8_t actual[6], expected[6];
	return netlib_getmacaddr(StaIf, actual) == 0 && esp_wifi_sta_read_mac(expected) == 0
	       && memcmp(actual, expected, sizeof(actual)) == 0
	       && (mode != OW_AP || (netlib_getmacaddr(ApIf, actual) == 0 && esp_wifi_softap_read_mac(expected) == 0
				 && memcmp(actual, expected, sizeof(actual)) == 0)) ? 0 : -ENODEV;
}

bool on_link(in_addr_t local, in_addr_t mask, const uint8_t peer[4])
{
	uint8_t local_bytes[4];
	memcpy(local_bytes, &local, sizeof(local_bytes));
	const uint32_t host_bits = ~ntohl(mask);
	const uint32_t local_host = ntohl(local) & host_bits;
	const in_addr_t dest = addr(peer);
	const uint32_t peer_host = ntohl(dest) & host_bits;
	const bool valid_local = mask && host_bits >= 3 && (host_bits & (host_bits + 1)) == 0
				 && ow_peer_valid(local_bytes) && local_host != 0 && local_host != host_bits;
	return valid_local && (ow_peer_broadcast(peer)
			      || (ow_peer_valid(peer) && dest != local && (local & mask) == (dest & mask)
				  && peer_host != 0 && peer_host != host_bits));
}

int request_lease(const ow_network &net, dhcpc_state &lease)
{
	if (clear_ipv4(StaIf) != 0) {
		return -EIO;
	}

	uint8_t mac[6];

	if (netlib_getmacaddr(StaIf, mac) != 0) {
		return -ENODEV;
	}

	void *client = dhcpc_open(StaIf, mac, sizeof(mac));

	if (!client) {
		return -EIO;
	}

	// Synchronous only on this worker. The pinned client limits both passes
	// to two receives with SO_RCVTIMEO (configuration checked at build time).
	// dhcpc_cancel() joins only its own async task and cannot cancel this call.
	int ret = dhcpc_request(client, &lease);
	dhcpc_close(client);

	if (ret < 0 || halt.load() || !openbl_wifi_sta_associated(net.ssid) || lease.lease_time < 2
	    || !on_link(lease.ipaddr.s_addr, lease.netmask.s_addr, net.peer.addr)) {
		return ret < 0 ? -ETIMEDOUT : -EADDRNOTAVAIL;
	}

	// No default router or DNS is needed: this is an IPv4 on-link peer.
	ret = netlib_set_ipv4netmask(StaIf, &lease.netmask);
	return ret < 0 ? -EIO : normalized(netlib_set_ipv4addr(StaIf, &lease.ipaddr));
}

int start_mavlink(const char *iface, const ow_peer &peer)
{
	if (Mavlink::get_instance_for_network_port(peer.local_port)) {
		return -EBUSY;
	}

	char local[6], remote[6], ip[16];
	snprintf(local, sizeof(local), "%u", peer.local_port);
	snprintf(remote, sizeof(remote), "%u", peer.remote_port);
	snprintf(ip, sizeof(ip), "%u.%u.%u.%u", peer.addr[0], peer.addr[1], peer.addr[2], peer.addr[3]);
	const char *options[16] = {"mavlink", "start", "-u", local, "-o", remote, "-r", "20000", "-x"};
	unsigned count = 9;

	if (ow_peer_broadcast(peer.addr)) {
		options[count++] = "-p";
		options[count++] = "-n";
		options[count++] = iface;

	} else {
		options[count++] = "-t";
		options[count++] = ip;
	}

	char *argv[16]{};

	for (unsigned i = 0; i < count; ++i) {
		argv[i] = const_cast<char *>(options[i]);
	}

	// start's 100 ms instance-count wait is not a socket-ready guarantee. The
	// boot script starts USB first; this is the sole owner of the UDP instance.
	(void)mavlink_main(count, argv);
	const uint64_t deadline = hrt_absolute_time() + 3000000;

	while (hrt_absolute_time() < deadline) {
		Mavlink *instance = Mavlink::get_instance_for_network_port(peer.local_port);

		if (instance && instance->running() && instance->get_socket_fd() >= 0) {
			return 0;
		}

		px4_usleep(TickUs);
	}

	// Uncertain startup ownership: do not start a second instance or tear down
	// its interface behind it. A reboot is required after this failed guard.
	return -EBUSY;
}

int stop_mavlink(uint16_t port)
{
	char local[6];
	snprintf(local, sizeof(local), "%u", port);
	const char *options[] = {"mavlink", "stop", "-u", local};
	char *argv[5]{};

	for (unsigned i = 0; i < 4; ++i) {
		argv[i] = const_cast<char *>(options[i]);
	}

	return mavlink_main(4, argv) == 0 ? 0 : -EBUSY;
}

int run_station(const ow_network &net)
{
	if (iface_up(ApIf)) {
		return -EBUSY;
	}

	int rc = normalized(netlib_ifup(StaIf));

	if (rc == 0 && !halt.load()) {
		state.store(State::Associating);
		rc = openbl_wifi_sta_associate(net.ssid, net.key);
	}

	if (rc == 0) {
		const uint64_t deadline = hrt_absolute_time() + AssocTimeout;

		while (!halt.load() && !openbl_wifi_sta_associated(net.ssid) && hrt_absolute_time() < deadline) {
			px4_usleep(100000);
		}

		if (!halt.load() && !openbl_wifi_sta_associated(net.ssid)) {
			rc = -ETIMEDOUT;
		}
	}

	while (rc == 0 && !halt.load()) {
		state.store(State::Dhcp);
		dhcpc_state lease{};
		rc = request_lease(net, lease);

		if (rc != 0) {
			break;
		}

		rc = start_mavlink(StaIf, net.peer);

		if (rc != 0) {
			return rc;
		}

		state.store(State::StaUp);
		const uint64_t renewal = hrt_absolute_time() + (uint64_t)lease.lease_time * 500000;
		uint64_t last_check = 0;

		while (!halt.load() && hrt_absolute_time() < renewal) {
			const uint64_t now = hrt_absolute_time();

			if (now - last_check >= 100000) {
				if (!openbl_wifi_sta_associated(net.ssid)) {
					rc = -ENOLINK;
					break;
				}

				last_check = now;
			}

			px4_usleep(TickUs);
		}

		if (stop_mavlink(net.peer.local_port) != 0) {
			return -EBUSY;
		}
	}

	const int down = netlib_ifdown(StaIf);
	const int cleared = clear_ipv4(StaIf);

	if (down != 0 || cleared != 0 || iface_up(StaIf)) {
		return -EBUSY;
	}

	return rc;
}

int run_ap(const ow_network &net)
{
	if (iface_up(StaIf)) {
		return -EBUSY;
	}

	int rc = openbl_wlan_manage_ap_recovery();

	if (rc != 0) {
		return rc;
	}

	const in_addr local{addr(ApAddress)};
	const in_addr mask{htonl(UINT32_C(0xffffff00))};
	const in_addr none{};

	if (netlib_set_dripv4addr(ApIf, &none) < 0 || netlib_set_ipv4netmask(ApIf, &mask) < 0
	    || netlib_set_ipv4addr(ApIf, &local) < 0 || !on_link(local.s_addr, mask.s_addr, net.peer.addr)) {
		(void)clear_ipv4(ApIf);
		return -EIO;
	}

	if (halt.load()) {
		(void)clear_ipv4(ApIf);
		return 0;
	}

	// The AP has one lease. Use that address for MAVLink without waiting
	// for a discovery frame from the GCS.
	ow_peer peer = net.peer;

	if (ow_peer_broadcast(peer.addr)) {
		constexpr uint8_t default_lease[4] = OW_AP_PEER_INIT;
		memcpy(peer.addr, default_lease, sizeof(peer.addr));
	}

	rc = openbl_wifi_ap_prepare(net.ssid, net.key);

	if (rc == 0 && !halt.load()) {
		rc = normalized(netlib_ifup(ApIf));
	}

	openbl_wifi_ap_clear_pending();
	bool service_attempted = false;

	if (rc == 0 && !halt.load()) {
		state.store(State::Dhcp);
		rc = dhcpd_set_startip(ntohl(addr(peer.addr)));

		if (rc == 0) {
			service_attempted = true;
			rc = dhcpd_start(ApIf);
		}

		if (rc >= 0 && !openbl_wifi_dhcp_ready()) {
			rc = -EIO;
		}
	}

	if (rc == 0 && !halt.load()) {
		rc = start_mavlink(ApIf, peer);

		if (rc != 0) {
			return rc;
		}

		state.store(State::ApUp);

		// The monitor owns timeout recovery so interactive input can finish.
		while (!halt.load()) {
			if (!openbl_wifi_dhcp_ready()) {
				rc = -ENETDOWN;
				break;
			}

			px4_usleep(TickUs);
		}

		if (stop_mavlink(net.peer.local_port) != 0) {
			return -EBUSY;
		}
	}

	const bool stopped = !service_attempted || dhcpd_stop() == 0;
	const int down = netlib_ifdown(ApIf);
	const int cleared = clear_ipv4(ApIf);
	return !stopped || down != 0 || cleared != 0 || iface_up(ApIf) ? -EBUSY : rc;
}

int run_network(int, char **)
{
	ow_profile profile = pending;
	ow_clear(&pending, sizeof(pending));
	int rc = register_interfaces(profile.mode);

	if (rc == 0 && profile.mode == OW_AP && !halt.load()) {
		rc = run_ap(profile.ap);

	} else if (rc == 0 && profile.mode == OW_STA) {
		for (unsigned attempt = 0; attempt < Attempts && !halt.load(); ++attempt) {
			rc = run_station(profile.sta);

			if (rc == 0 || rc == -EBUSY || halt.load() || attempt + 1 == Attempts) {
				break;
			}

			state.store(State::Retry);
			wait_interruptible(hrt_absolute_time() + (attempt + 1) * RetryDelay);
		}
	}

	ow_clear(&profile, sizeof(profile));
	last_error.store(rc);
	state.store(rc == 0 ? State::Off : State::Failed);
	running.store(false);
	return rc;
}
} // namespace

const char *ow_mode_name(ow_mode mode)
{
	switch (mode) {
	case OW_STA: return "STA";
	case OW_AP: return "AP";
	case OW_OFF: return "OFF";
	}

	return "invalid";
}

int ow_network_start(const ow_profile &profile)
{
	if (ow_profile_validate(&profile) != 0 || profile.mode == OW_OFF || !ow_board_wifi_ready()) {
		return -EINVAL;
	}

	bool expected = false;

	if (!running.compare_exchange(&expected, true)) {
		return -EBUSY;
	}

	last_error.store(0);
	pending = profile;
	halt.store(false);
	state.store(State::Starting);
	const int id = px4_task_spawn_cmd("openbl_wifi", SCHED_DEFAULT, SCHED_PRIORITY_DEFAULT, 12288, run_network, nullptr);

	if (id < 0) {
		ow_clear(&pending, sizeof(pending));
		last_error.store(id);
		state.store(State::Failed);
		running.store(false);
		return id;
	}

	return 0;
}

int ow_network_stop()
{
	halt.store(true);
	const uint64_t deadline = hrt_absolute_time() + 20000000;

	while (running.load() && hrt_absolute_time() < deadline) {
		px4_usleep(100000);
	}

	if (running.load() || iface_up(StaIf) || iface_up(ApIf) || openbl_wifi_dhcp_ready() || last_error.load() == -EBUSY) {
		return -EBUSY;
	}

	state.store(State::Off);
	return 0;
}

int ow_network_error()
{
	const int error = last_error.load();
	return error == 0 && ow_network_ap_timed_out() ? -ETIMEDOUT : error;
}

bool ow_network_ap_timed_out()
{
	return running.load() && !halt.load() && state.load() == State::ApUp && openbl_wlan_ap_tx_timed_out();
}

unsigned ow_network_ap_timeouts()
{
	return openbl_wlan_ap_tx_timeouts();
}

const char *ow_network_status()
{
	switch (state.load()) {
	case State::Off: return "OFF";
	case State::Starting: return "starting";
	case State::Associating: return "associating";
	case State::Dhcp: return "DHCP";
	case State::StaUp: return "STA ready";
	case State::ApUp:
		if (halt.load()) {
			return "AP stopping";
		}

		return ow_network_ap_timed_out() ? "AP TX timed out" : "AP ready (lease service bound)";
	case State::Retry: return "waiting to retry";
	case State::Failed: return "failed; see interface status";
	}

	return "unknown";
}
