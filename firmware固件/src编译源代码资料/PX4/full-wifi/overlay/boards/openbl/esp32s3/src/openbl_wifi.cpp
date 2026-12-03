#include "openbl_wifi_flash.h"
#include "openbl_wifi_net.hpp"
#include "openbl_wifi_control.hpp"
#include "openbl_battery_adc.h"

#include <drivers/drv_hrt.h>
#include <px4_platform_common/defines.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <poll.h>
#include <pthread.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>

#if !defined(CONFIG_SERIAL_TERMIOS) || !defined(CONFIG_NSH_DISABLEBG) || !defined(CONFIG_SCHED_WAITPID) \
	|| defined(CONFIG_NSH_TELNET) || defined(CONFIG_NSH_ALTCONDEV)
# error "openbl_wifi requires foreground credential input without telnet or alternate console"
#endif

namespace
{
pthread_mutex_t command_lock = PTHREAD_MUTEX_INITIALIZER;

class PrivateInput
{
public:
	int begin();
	int line(const char *prompt, char *out, size_t cap);
	int finish();
	~PrivateInput() { (void)finish(); if (_guarded) { ow_control_input(false); } }

private:
	termios _saved{};
	uint64_t _end{};
	bool _active{};
	bool _tty{};
	bool _guarded{};
	bool _skip_lf{};
};

int PrivateInput::begin()
{
	ow_control_input(true);
	_guarded = true;
	_tty = isatty(STDIN_FILENO);

	if (_tty) {
		if (tcgetattr(STDIN_FILENO, &_saved) < 0) {
			return -errno;
		}

		termios raw = _saved;
		raw.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG);
		raw.c_iflag = 0;
		raw.c_cc[VMIN] = 1;
		raw.c_cc[VTIME] = 0;

		if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) < 0) {
			return -errno;
		}

		_active = true;
		termios check{};

		if (tcgetattr(STDIN_FILENO, &check) < 0 || (check.c_lflag & (ECHO | ECHONL | ICANON | ISIG))
		    || tcflush(STDIN_FILENO, TCIFLUSH) < 0) {
			return -ENOTSUP;
		}

	} else {
		// MAVLink Console uses pipes, not a terminal. Never fall back to a
		// regular file: credentials must not be read from a saved script.
		struct stat input{}, output{};

		if (fstat(STDIN_FILENO, &input) < 0 || fstat(STDOUT_FILENO, &output) < 0
		    || !S_ISFIFO(input.st_mode) || !S_ISFIFO(output.st_mode)) {
			return -ENOTTY;
		}

		_active = true;
	}

	_end = hrt_absolute_time() + 180000000;
	return 0;
}

int PrivateInput::finish()
{
	if (!_active) {
		return 0;
	}

	_active = false;

	if (_tty) {
		const int flush = tcflush(STDIN_FILENO, TCIFLUSH);
		const int restore = tcsetattr(STDIN_FILENO, TCSANOW, &_saved);
		return flush == 0 && restore == 0 ? 0 : -EIO;
	}

	// Consume a trailing LF/pasted bytes before returning ownership to NSH.
	// Bound the drain, even if a remote terminal keeps sending input.
	pollfd fd{};
	fd.fd = STDIN_FILENO;
	fd.events = POLLIN;

	for (unsigned i = 0; i < 512 && poll(&fd, 1, 0) > 0 && (fd.revents & POLLIN); ++i) {
		unsigned char byte;

		if (read(STDIN_FILENO, &byte, 1) != 1) {
			break;
		}
	}

	return 0;
}

int PrivateInput::line(const char *prompt, char *out, size_t cap)
{
	if (!_active || cap < 2) {
		return -EINVAL;
	}

	ow_clear(out, cap);
	printf("%s", prompt);
	fflush(stdout);
	pollfd fd{};
	fd.fd = STDIN_FILENO;
	fd.events = POLLIN;
	size_t size = 0;
	bool overflow = false;

	while (hrt_absolute_time() < _end) {
		const int rv = poll(&fd, 1, 250);

		if (rv == 0 || (rv < 0 && errno == EINTR)) {
			continue;
		}

		if (rv < 0 || !(fd.revents & POLLIN)) {
			return -EIO;
		}

		unsigned char byte;

		if (read(STDIN_FILENO, &byte, 1) != 1 || byte == 0 || byte == 0x1b || byte == 3) {
			return -ECANCELED;
		}

		if (_skip_lf) {
			_skip_lf = false;

			if (byte == '\n') {
				continue;
			}
		}

		if (byte == '\r' || byte == '\n') {
			_skip_lf = byte == '\r';
			puts("");
			return overflow ? -E2BIG : 0;
		}

		if (byte == '\b' || byte == 127) {
			if (size != 0 && !overflow) {
				out[--size] = 0;
			}

		} else if (byte < 32) {
			return -EINVAL;

		} else if (size + 1 < cap) {
			out[size++] = (char)byte;

		} else {
			overflow = true;
		}
	}

	return -ETIMEDOUT;
}

void show_settings(const char *label, const ow_network &net)
{
	printf("%s credentials: SSID %s, password %s; provisioned %s\n", label,
	       net.ssid[0] ? "set" : "unset", net.key[0] ? "set" : "unset", ow_network_provisioned(&net) ? "yes" : "no");
}

int edit_network(PrivateInput &io, ow_network &net)
{
	char entry[OW_KEY_MAX + 1]{};
	int rc = io.line("SSID (empty keeps existing): ", entry, OW_SSID_MAX + 1);

	if (rc == 0 && entry[0]) {
		ow_clear(net.ssid, sizeof(net.ssid));
		strlcpy(net.ssid, entry, sizeof(net.ssid));
	}

	if (rc == 0) {
		rc = io.line("WPA2 password (8-63; empty keeps existing; not echoed): ", entry, sizeof(entry));
	}

	if (rc == 0 && entry[0]) {
		ow_clear(net.key, sizeof(net.key));
		strlcpy(net.key, entry, sizeof(net.key));
	}

	ow_clear(entry, sizeof(entry));
	return rc;
}

int configure(ow_profile &draft, bool can_save)
{
	if (!can_save) {
		return -EROFS;
	}

	puts("WiFi credentials only; use WIFI_* parameters for mode and link settings.");
	puts("Disable terminal logging/local echo. Empty keeps existing; new input replaces it. Ctrl-C cancels.");
	PrivateInput io;
	int rc = io.begin();
	char entry[12]{};
	ow_link_params link{};
	ow_network *selected = nullptr;

	if (rc == 0) {
		rc = ow_read_link_params(link);
	}

	if (rc == 0) {
		rc = io.line("Edit credentials STA / AP (empty uses WIFI_MODE): ", entry, sizeof(entry));
	}

	if (rc == 0) {
		if (!strcmp(entry, "STA") || (!entry[0] && link.mode == OW_STA)) {
			selected = &draft.sta;

		} else if (!strcmp(entry, "AP") || (!entry[0] && link.mode == OW_AP)) {
			selected = &draft.ap;

		} else {
			rc = -EINVAL;
		}
	}

	if (rc == 0) {
		rc = edit_network(io, *selected);
	}

	// The old wire format is retained for app-only rollback. The record's mode
	// stays OFF; new firmware takes mode/endpoints only from PX4 parameters.
	draft.mode = OW_OFF;

	if (rc == 0) {
		rc = ow_profile_validate(&draft);

		if (rc == 0 && !ow_network_provisioned(selected)) {
			rc = -ENOKEY;
		}
	}

	if (rc == 0) {
		rc = io.line("Type SAVE to replace saved credentials and reapply WiFi; Enter cancels: ", entry, sizeof(entry));
	}

	if (io.finish() != 0) {
		rc = -EIO;
	}

	if (rc == 0) {
		rc = strcmp(entry, "SAVE") == 0 ? ow_control_save(draft) : -ECANCELED;

		if (rc == 0) {
			puts("Saved. WiFi reapplies after one second; USB stays available. Credentials remain editable.");
			puts("MAVLink and this Flash store are not encrypted at the application layer.");
		}
	}

	ow_clear(entry, sizeof(entry));
	return rc;
}

int forget()
{
	PrivateInput io;
	int rc = io.begin();
	char entry[12]{};

	if (rc == 0) {
		rc = io.line("Type FORGET to stop WiFi and remove both saved profiles: ", entry, sizeof(entry));
	}

	if (io.finish() != 0) {
		rc = -EIO;
	}

	if (rc == 0) {
		rc = strcmp(entry, "FORGET") == 0 ? ow_control_forget() : -ECANCELED;

		if (rc == 0) {
			puts("Forget queued; WiFi will stop. Check status over USB for completion.");
		}
	}

	ow_clear(entry, sizeof(entry));
	return rc;
}

int battery_readout()
{
	uint32_t sum = 0;
	unsigned valid = 0;

	for (unsigned i = 0; i < 6; ++i) {
		const uint32_t mv = openbl_battery_adc_mv();

		if (mv != UINT32_MAX && i != 0) {
			sum += mv;
			++valid;
		}
	}

	if (valid == 0) {
		struct openbl_battery_diag_s diag;
		openbl_battery_adc_diag(&diag);
		puts("Battery ADC unavailable (GPIO2/ADC1_CH1 setup failed)");
		printf("ADC diag: init %d, open %d, trigger %d, read %d (errno %d), channel %d, data %ld\n",
		       diag.init, diag.open_result, diag.trigger, diag.read_result, diag.read_errno,
		       diag.channel, (long)diag.data);
		return -EIO;
	}

	const uint32_t pin_mv = sum / valid;
	const uint32_t pack_mv = pin_mv * 11;
	printf("Battery ADC: %lu mV at pin, %lu.%02lu V pack (11:1 divider)\n",
	       (unsigned long)pin_mv, (unsigned long)(pack_mv / 1000), (unsigned long)(pack_mv % 1000 / 10));
	return 0;
}

int input_probe()
{
	PrivateInput io;
	int rc = io.begin();
	char trial[24]{};

	if (rc == 0) {
		rc = io.line("Enter nonsecret test string openbl-fixture: ", trial, sizeof(trial));
	}

	if (io.finish() != 0) {
		rc = -EIO;
	}

	if (rc == 0) {
		rc = strcmp(trial, "openbl-fixture") == 0 ? 0 : -EINVAL;
	}

	ow_clear(trial, sizeof(trial));

	if (rc == 0) {
		puts("Private input check passed");
	}

	return rc;
}

int command(const char *verb)
{
	if (!strcmp(verb, "probe")) {
		return input_probe();
	}

	if (!strcmp(verb, "boot")) {
		return ow_control_boot();
	}

	if (!strcmp(verb, "stop")) {
		return ow_control_off();
	}

	if (!strcmp(verb, "battery")) {
		return battery_readout();
	}

	ow_profile profile;
	int committed = 0;
	const int storage = ow_control_load(profile, committed);
	const bool can_save = storage == 0 && ow_board_store_writable();
	int rc = 0;

	if (!strcmp(verb, "status")) {
		ow_link_params link{};
		rc = ow_read_link_params(link);
		printf("WiFi runtime: %s; network error: %d; apply error: %d; store: %d; committed: %d; persistence: %s\n",
		       ow_network_status(), ow_network_error(), ow_control_error(), storage, committed, can_save ? "enabled" : "locked");
		printf("WiFi AP TX timeouts: %u\n", ow_network_ap_timeouts());
		printf("Forget pending: %s\n", ow_control_forget_pending() ? "yes" : "no");
		show_settings("STA", profile.sta);
		show_settings("AP", profile.ap);

		if (rc == 0) {
			ow_profile_apply_link(&profile, &link);
			const ow_peer &peer = profile.mode == OW_AP ? profile.ap.peer : profile.sta.peer;
			printf("WIFI_MODE: %ld (%s); effective UDP %u.%u.%u.%u:%u (local %u); %s\n", (long)link.mode,
			       ow_mode_name(profile.mode), peer.addr[0], peer.addr[1], peer.addr[2], peer.addr[3],
			       peer.remote_port, peer.local_port, ow_peer_broadcast(peer.addr) ? "broadcast discovery" : "fixed peer");
		}

	} else if (!strcmp(verb, "config")) {
		rc = configure(profile, can_save);

	} else if (!strcmp(verb, "forget")) {
		rc = can_save ? forget() : -EROFS;

	} else {
		puts("Usage: openbl_wifi config|status|stop|forget|probe|battery");
		rc = -EINVAL;
	}

	ow_clear(&profile, sizeof(profile));
	return rc;
}
} // namespace

extern "C" __EXPORT int openbl_wifi_main(int argc, char *argv[]);

int openbl_wifi_main(int argc, char *argv[])
{
	if (argc != 2) {
		puts("Usage: openbl_wifi config|status|stop|forget|probe|battery");
		return 1;
	}

	if (pthread_mutex_trylock(&command_lock) != 0) {
		puts("Another WiFi command is active");
		return 1;
	}

	const int rc = command(argv[1]);
	pthread_mutex_unlock(&command_lock);

	if (rc != 0) {
		printf("WiFi request not completed (%d)\n", rc);
	}

	return rc != 0;
}
