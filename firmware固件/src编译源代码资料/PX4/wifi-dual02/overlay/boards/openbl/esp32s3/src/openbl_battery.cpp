#include "openbl_battery_adc.h"

#include <drivers/drv_hrt.h>
#include <px4_platform_common/atomic.h>
#include <px4_platform_common/defines.h>
#include <px4_platform_common/tasks.h>
#include <px4_platform_common/time.h>
#include <uORB/Publication.hpp>
#include <uORB/topics/battery_status.h>
#include <uORB/topics/vehicle_status.h>

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <pthread.h>

namespace
{
constexpr uint64_t PublishInterval = 1000000;
constexpr uint64_t StopTimeout = 3000000;
constexpr uint32_t WaitSlice = 20000;
constexpr float PinMvToPackV = 0.011f; // GPIO2/ADC1: millivolts through the 11:1 divider.

pthread_mutex_t command_lock = PTHREAD_MUTEX_INITIALIZER;
px4::atomic<bool> running{false};
px4::atomic<bool> halt{false};
px4::atomic<uint32_t> last_pin_mv{UINT32_MAX};
px4::atomic<int> last_error{0};

void wait_until(uint64_t deadline)
{
	while (!halt.load()) {
		const uint64_t now = hrt_absolute_time();

		if (now >= deadline) {
			break;
		}

		const uint64_t remaining = deadline - now;
		px4_usleep(remaining < WaitSlice ? static_cast<unsigned>(remaining) : WaitSlice);
	}
}

int run_battery(int, char **)
{
	// Scope the publishers so stop/start cannot overlap their advertisements.
	// This bench module must not run alongside Commander or another battery driver.
	{
		uORB::Publication<battery_status_s> battery_pub{ORB_ID(battery_status)};
		uORB::Publication<vehicle_status_s> status_pub{ORB_ID(vehicle_status)};

		battery_status_s battery{};
		battery.id = 1; // The pinned MAVLink stream converts this to zero-based ID 0.
		battery.source = battery_status_s::SOURCE_POWER_MODULE;
		battery.cell_count = 0; // Stock BATTERY_STATUS puts total voltage in voltages[0].
		battery.warning = battery_status_s::WARNING_NONE;

		// PX4 090e22da BATTERY_STATUS and SYS_STATUS multiply these fields by 100
		// without translating the uORB -1 sentinel. -0.01 produces MAVLink -1
		// (unknown), not -100 cA or -100 percent, in BOTH stock streams.
		battery.current_a = -0.01f;
		battery.remaining = -0.01f;
		battery.current_average_a = -1.f;
		battery.discharged_mah = -1.f;
		battery.scale = -1.f;
		battery.temperature = NAN;
		battery.time_remaining_s = NAN;

		vehicle_status_s status{};
		status.arming_state = vehicle_status_s::ARMING_STATE_DISARMED;
		status.nav_state = vehicle_status_s::NAVIGATION_STATE_MANUAL;
		status.nav_state_user_intention = vehicle_status_s::NAVIGATION_STATE_MANUAL;
		status.nav_state_timestamp = hrt_absolute_time();
		status.vehicle_type = vehicle_status_s::VEHICLE_TYPE_ROTARY_WING;
		status.hil_state = vehicle_status_s::HIL_STATE_OFF;
		status.system_type = 2; // MAV_TYPE_QUADROTOR; match the bench MAV_TYPE default.
		status.system_id = 1;
		status.component_id = 1; // MAV_COMP_ID_AUTOPILOT1.
		status.failsafe = false;

		// Display-only STANDBY and AUTOPILOT_VERSION support for the stock links.
		// No checks or arming implementation: never publish actuator_armed,
		// vehicle_control_mode, or output topics from this module.
		status.pre_flight_checks_pass = true;

		while (!halt.load()) {
			const uint64_t deadline = hrt_absolute_time() + PublishInterval;
			const uint32_t pin_mv = openbl_battery_adc_mv();
			battery.timestamp = hrt_absolute_time();
			battery.connected = pin_mv != UINT32_MAX;
			battery.voltage_v = battery.connected ? static_cast<float>(pin_mv) * PinMvToPackV : 0.f;
			status.timestamp = battery.timestamp;

			const bool battery_ok = battery_pub.publish(battery);
			const bool status_ok = status_pub.publish(status);
			last_pin_mv.store(pin_mv);
			last_error.store(battery_ok && status_ok ? 0 : -EIO);
			wait_until(deadline);
		}
	}

	// Only release the start guard after both publications have been cleaned up.
	running.store(false);
	return 0;
}

int start()
{
	if (running.load()) {
		puts(halt.load() ? "Battery telemetry is still stopping" : "Battery telemetry is already running");
		return halt.load() ? -EBUSY : 0;
	}

	last_pin_mv.store(UINT32_MAX);
	last_error.store(0);
	halt.store(false);
	running.store(true);
	const int id = px4_task_spawn_cmd("openbl_battery", SCHED_DEFAULT, SCHED_PRIORITY_DEFAULT, 4096, run_battery, nullptr);

	if (id < 0) {
		last_error.store(id);
		running.store(false);
		return id;
	}

	return 0;
}

int stop()
{
	halt.store(true);
	const uint64_t deadline = hrt_absolute_time() + StopTimeout;

	while (running.load() && hrt_absolute_time() < deadline) {
		px4_usleep(WaitSlice);
	}

	// Do not force-delete a task inside ADC/uORB code or allow another worker
	// to start if a driver is still blocked. A later stop can wait again.
	return running.load() ? -ETIMEDOUT : 0;
}

int print_status()
{
	const bool active = running.load();
	printf("Battery telemetry: %s; last publish/spawn error: %d\n",
	       active ? (halt.load() ? "stopping" : "running (1 Hz)") : "stopped", last_error.load());
	const uint32_t pin_mv = last_pin_mv.load();

	if (pin_mv == UINT32_MAX) {
		puts("Battery: no valid ADC sample");

	} else {
		printf("Battery last sample: %.3f V pack (%lu mV at pin, 11:1 divider)\n",
		       static_cast<double>(static_cast<float>(pin_mv) * PinMvToPackV), static_cast<unsigned long>(pin_mv));
	}

	puts("Bench display only: DISARMED/MANUAL, no arming or actuator outputs");
	return 0;
}

int command(const char *verb)
{
	if (!strcmp(verb, "start")) {
		return start();
	}

	if (!strcmp(verb, "stop")) {
		return stop();
	}

	if (!strcmp(verb, "status")) {
		return print_status();
	}

	puts("Usage: openbl_battery start|status|stop");
	return -EINVAL;
}
} // namespace

extern "C" __EXPORT int openbl_battery_main(int argc, char *argv[]);

int openbl_battery_main(int argc, char *argv[])
{
	if (argc != 2) {
		puts("Usage: openbl_battery start|status|stop");
		return 1;
	}

	// USB and WiFi MAVLink consoles may issue commands concurrently.
	if (pthread_mutex_trylock(&command_lock) != 0) {
		puts("Another battery command is active");
		return 1;
	}

	const int rc = command(argv[1]);
	pthread_mutex_unlock(&command_lock);

	if (rc != 0) {
		printf("Battery request not completed (%d)\n", rc);
	}

	return rc != 0;
}
