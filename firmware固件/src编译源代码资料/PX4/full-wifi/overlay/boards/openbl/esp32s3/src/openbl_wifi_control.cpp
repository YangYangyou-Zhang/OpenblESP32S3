#include "openbl_wifi_control.hpp"
#include "openbl_wifi_flash.h"
#include "openbl_wifi_net.hpp"

#include <drivers/drv_hrt.h>
#include <lib/parameters/param.h>
#include <px4_platform_common/atomic.h>
#include <px4_platform_common/tasks.h>
#include <px4_platform_common/time.h>
#include <uORB/Subscription.hpp>
#include <uORB/topics/parameter_update.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>

namespace
{
constexpr uint64_t ApplyDelay = 1000000;

pthread_mutex_t control_lock = PTHREAD_MUTEX_INITIALIZER;
px4::atomic<bool> monitor_running{false};
px4::atomic<unsigned> credential_revision{0};
px4::atomic<int> apply_error{0};
px4::atomic<bool> forget_pending{false};
// Protected by control_lock. Do not hold the lock during interactive input.
bool input_active{};
uint64_t input_quiet_until{};

int load_profile(ow_profile &profile, int &committed)
{
	ow_profile_defaults(&profile);
	committed = 0;
	ow_store store{};
	int rc = ow_board_store(&store);

	if (rc == 0) {
		rc = ow_store_load_ex(&store, &profile, &committed);
	}

	if (rc == 0 && !ow_network_provisioned(&profile.ap)) {
		// Old records may contain an AP placeholder or only STA credentials.
		ow_profile defaults;
		ow_profile_defaults(&defaults);
		profile.ap = defaults.ap;
	}

	return rc;
}

int unchanged_link(const ow_link_params &link, unsigned revision)
{
	ow_link_params latest{};
	const int rc = ow_read_link_params(latest);

	if (rc != 0) {
		return rc;
	}

	return memcmp(&latest, &link, sizeof(latest)) == 0 && credential_revision.load() == revision ? 0 : -EAGAIN;
}

int apply(const ow_link_params &link, unsigned revision)
{
	int rc = ow_network_stop();

	if (rc != 0) {
		return rc;
	}

	// PARAM_SET does not take control_lock. A slow stop must not restart the
	// old mode/endpoint after the user has already requested another setting.
	rc = unchanged_link(link, revision);

	if (rc != 0 || link.mode == OW_OFF) {
		return rc;
	}

	ow_profile profile;
	int committed = 0;
	rc = load_profile(profile, committed);

	if (rc == 0) {
		ow_profile_apply_link(&profile, &link);
		const ow_network &net = profile.mode == OW_AP ? profile.ap : profile.sta;

		if ((profile.mode == OW_STA && !committed) || !ow_network_provisioned(&net)) {
			rc = -ENOKEY;

		} else {
			// Store reads can also block. Recheck immediately before spawning.
			rc = unchanged_link(link, revision);

			if (rc == 0) {
				rc = ow_network_start(profile);
			}
		}
	}

	ow_clear(&profile, sizeof(profile));
	return rc;
}

int set_wifi_param(const char *name, int32_t value)
{
	const param_t handle = param_find(name);
	return handle != PARAM_INVALID && param_set(handle, &value) == 0 ? 0 : -EIO;
}

int select_boot_mode(const ow_link_params &link)
{
	const param_t auto_handle = param_find("WIFI_AP_AUTO");
	int32_t ap_auto = 0;

	if (auto_handle == PARAM_INVALID || param_get(auto_handle, &ap_auto) != 0) {
		return -EIO;
	}

	int32_t mode = link.mode == OW_STA ? OW_STA : OW_OFF;

	if (ap_auto == 1) {
		mode = OW_AP;
	}

	return mode == link.mode ? 0 : set_wifi_param("WIFI_MODE", mode);
}

// Called only by the boot-owned monitor, with control_lock already held.
int forget_stored_profile()
{
	int rc = ow_network_stop();
	ow_store store{};

	if (rc == 0) {
		rc = ow_board_store_writable() ? ow_board_store(&store) : -EROFS;
	}

	if (rc == 0) {
		rc = ow_store_forget(&store);
	}

	if (rc == 0) {
		rc = set_wifi_param("WIFI_AP_AUTO", 0);
	}

	if (rc == 0) {
		rc = set_wifi_param("WIFI_MODE", OW_OFF);
	}

	if (rc == 0) {
		rc = param_save_default(true);
	}

	return rc;
}

int monitor(int, char **)
{
	uORB::Subscription subscription{ORB_ID(parameter_update)};
	ow_link_params observed{};
	unsigned revision = credential_revision.load();
	bool first = true;
	bool ap_retry_used = false;
	uint64_t due = 0;
	uint64_t last_read = 0;

	for (;;) {
		parameter_update_s update{};
		const uint64_t now = hrt_absolute_time();
		const unsigned current_revision = credential_revision.load();

		if (first || subscription.update(&update) || current_revision != revision || now - last_read >= 1000000) {
			ow_link_params next{};
			const int rc = ow_read_link_params(next);
			last_read = now;

			if (rc != 0) {
				next.mode = OW_OFF;
				apply_error.store(rc);
			}

			const bool changed = memcmp(&next, &observed, sizeof(next)) != 0 || current_revision != revision;

			if (changed) {
				ap_retry_used = false;
			}

			if (first || changed) {
				observed = next;
				revision = current_revision;
				due = now + ApplyDelay;
				first = false;
			}
		}

		pthread_mutex_lock(&control_lock);
		const uint64_t apply_now = hrt_absolute_time();

		if (forget_pending.load() && due == 0) {
			due = apply_now + ApplyDelay;
		}

		if (input_active) {
			// Still observe edits above, but never tear down the transport while
			// config/forget/probe owns its shell. End-of-input also resets this.
			input_quiet_until = apply_now + ApplyDelay;
		}

		if (due && due < input_quiet_until) {
			due = input_quiet_until;
		}

		// Retry only a still-running AP with a successful apply. A failed stop
		// or FORGET must not allow a late watchdog notification to start it again.
		const bool retry_ap = !due && !ap_retry_used && observed.mode == OW_AP && apply_error.load() == 0
				      && apply_now >= input_quiet_until && ow_network_ap_timed_out();

		if (!input_active && ((due && apply_now >= due) || retry_ap)) {
			if (forget_pending.load()) {
				const int rc = forget_stored_profile();
				apply_error.store(rc);
				printf("WiFi forget complete: result %d\n", rc);

				// Absorb this request and its own WIFI_MODE=0 notification. Do not
				// subsequently apply the pre-forget AP/STA snapshot on failure.
				ow_link_params latest{};

				if (ow_read_link_params(latest) == 0) {
					observed = latest;
				}

				revision = credential_revision.load();
				last_read = hrt_absolute_time();
				due = 0;
				forget_pending.store(false);

			} else {
				// A SAVE or parameter edit may have arrived while waiting for the
				// lock. Never restart from that stale snapshot.
				ow_link_params latest{};
				const int read_rc = ow_read_link_params(latest);
				const unsigned latest_revision = credential_revision.load();

				if (read_rc == 0 && memcmp(&latest, &observed, sizeof(latest)) == 0
				    && latest_revision == revision) {
					if (retry_ap) {
						ap_retry_used = true;
					}

					const int rc = apply(latest, revision);
					apply_error.store(rc);
					printf("WiFi %s: mode %ld, result %d\n", retry_ap ? "AP recovery" : "parameter apply", (long)latest.mode, rc);
					due = 0;

					if (rc == -EAGAIN) {
						// Parameters changed while stop/store access was blocked.
						// Only this case retries; EBUSY must stay fail-closed.
						first = true;
						due = hrt_absolute_time() + ApplyDelay;
					}

				} else if (read_rc != 0) {
					(void)ow_network_stop();
					apply_error.store(read_rc);
					due = 0;

				} else {
					ap_retry_used = false;
					observed = latest;
					revision = latest_revision;
					last_read = hrt_absolute_time();
					due = last_read + ApplyDelay;
				}
			}
		}

		pthread_mutex_unlock(&control_lock);

		px4_usleep(100000);
	}
}
} // namespace

int ow_read_link_params(ow_link_params &link)
{
	const char *names[] = {"WIFI_MODE", "WIFI_LPORT", "WIFI_RPORT", "WIFI_IP0", "WIFI_IP1", "WIFI_IP2", "WIFI_IP3"};
	int32_t *values[] = {&link.mode, &link.local_port, &link.remote_port, &link.ip[0], &link.ip[1], &link.ip[2], &link.ip[3]};

	for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
		const param_t handle = param_find(names[i]);

		if (handle == PARAM_INVALID || param_get(handle, values[i]) != 0) {
			return -ENOENT;
		}
	}

	return 0;
}

int ow_control_boot()
{
	if (monitor_running.load()) {
		return 0;
	}

	// NuttX tasks inherit stdio. A monitor started from a MAVLink Console
	// would keep its pipes alive forever, including in later radio workers.
	struct stat input{}, output{};

	if (fstat(STDIN_FILENO, &input) < 0 || fstat(STDOUT_FILENO, &output) < 0
	    || S_ISFIFO(input.st_mode) || S_ISFIFO(output.st_mode)) {
		return -EPERM;
	}

	bool expected = false;

	if (!monitor_running.compare_exchange(&expected, true)) {
		return 0;
	}

	ow_link_params link{};
	int rc = ow_read_link_params(link);

	if (rc == 0) {
		rc = select_boot_mode(link);
	}

	if (rc != 0) {
		monitor_running.store(false);
		return rc;
	}

	const int id = px4_task_spawn_cmd("wifi_params", SCHED_DEFAULT, SCHED_PRIORITY_DEFAULT, 8192, monitor, nullptr);

	if (id < 0) {
		monitor_running.store(false);
		return id;
	}

	return 0;
}

void ow_control_input(bool active)
{
	pthread_mutex_lock(&control_lock);
	input_active = active;
	input_quiet_until = hrt_absolute_time() + ApplyDelay;
	pthread_mutex_unlock(&control_lock);
}

int ow_control_load(ow_profile &profile, int &committed)
{
	pthread_mutex_lock(&control_lock);
	const int rc = load_profile(profile, committed);
	pthread_mutex_unlock(&control_lock);
	return rc;
}

int ow_control_save(const ow_profile &profile)
{
	pthread_mutex_lock(&control_lock);
	ow_store store{};
	int rc = forget_pending.load() ? -EBUSY : ow_board_store_writable() ? ow_board_store(&store) : -EROFS;

	if (rc == 0) {
		rc = ow_store_save(&store, &profile);
	}

	if (rc == 0) {
		credential_revision.store(credential_revision.load() + 1);
	}

	pthread_mutex_unlock(&control_lock);
	// The boot-owned monitor applies after a delay. Never stop the MAVLink
	// instance from inside its interactive shell before SAVE's reply is sent.
	return rc;
}

int ow_control_off()
{
	return set_wifi_param("WIFI_MODE", OW_OFF);
}

int ow_control_forget()
{
	pthread_mutex_lock(&control_lock);
	int rc = 0;

	if (!monitor_running.load()) {
		rc = -ENODEV;

	} else if (forget_pending.load()) {
		rc = -EBUSY;

	} else if (!ow_board_store_writable()) {
		rc = -EROFS;

	} else {
		forget_pending.store(true);
		credential_revision.store(credential_revision.load() + 1);
		input_quiet_until = hrt_absolute_time() + ApplyDelay;
	}

	pthread_mutex_unlock(&control_lock);
	// Only acceptance is acknowledged here. Teardown, revocation and parameter
	// persistence happen in the rcS-owned monitor after the shell has returned.
	return rc;
}

bool ow_control_forget_pending()
{
	return forget_pending.load();
}

int ow_control_error()
{
	return apply_error.load();
}
