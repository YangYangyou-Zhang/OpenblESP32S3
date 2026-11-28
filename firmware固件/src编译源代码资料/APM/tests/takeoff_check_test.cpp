// Link this harness with the actual takeoff_check.cpp under test, not a copy
// of its algorithm. See run_takeoff_tests.py. No motors or hardware are used.
#include "Copter.h"
#include <cstring>
#include <initializer_list>

uint32_t AP_HAL::now_ms = 5000;
static TestUtil test_util;
TestHAL hal{&test_util};
static unsigned failures = 0, checks = 0;

static void check(bool ok, const char *name)
{
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", name);
    }
}

int main()
{
#if FRAME_CONFIG == HELI_FRAME
    for (bool landed : {false, true}) {
        Copter c;
        c.ap.land_complete = landed;
        c.takeoff_check();
        check(c.motors->blocked && c.motors->changes == 0, "heli body remains a no-op");
        check(c.takeoff_check_warning_ms == 0 && test_util.calls == 0, "heli performs no checks");
    }
#else
    {
        Copter c;
        c.takeoff_check();
        check(!c.motors->blocked, "landed multicopter releases block without a load provider");
        check(c.motors->changes == 1 && c.messages.warnings == 0, "healthy release occurs exactly once");
    }
    for (float average : {95.0f, 95.01f}) {
        Copter c;
        test_util = TestUtil{};
        test_util.supported = true;
        test_util.average = average;
        c.takeoff_check();
        check(c.motors->blocked == (average > 95.0f), "CPU average threshold preserved");
        check(c.messages.warnings == unsigned(average > 95.0f), "CPU average warning preserved");
    }
    for (float peak : {99.5f, 99.51f}) {
        Copter c;
        test_util = TestUtil{};
        test_util.supported = true;
        test_util.peak = peak;
        c.takeoff_check();
        check(c.motors->blocked == (peak > 99.5f), "CPU peak threshold preserved");
    }
    {
        Copter c;
        c.ap.land_complete = false;
        test_util = TestUtil{};
        test_util.supported = true;
        test_util.average = 100;
#if HAL_WITH_ESC_TELEM
        c.esc_ok = false;
#endif
        c.takeoff_check();
        check(!c.motors->blocked && test_util.calls == 0, "airborne release does not run ground checks");
    }
    {
        Copter c;
        c.motors->blocked = false;
        test_util = TestUtil{};
        c.takeoff_check();
        check(c.motors->changes == 0 && test_util.calls == 0, "already unblocked is never re-blocked");
        check(c.takeoff_check_warning_ms == AP_HAL::now_ms, "idle warning timer refreshed");
#if HAL_WITH_ESC_TELEM
        check(c.takeoff_check_state.warning_ms == AP_HAL::now_ms && c.esc_calls == 0, "ESC warning timer refreshed");
#endif
    }
    {
        Copter c;
        test_util = TestUtil{};
        test_util.supported = true;
        test_util.average = 100;
        AP_HAL::now_ms = 2000;
        c.takeoff_check();
        check(c.messages.warnings == 0, "no CPU warning at exactly 2000 ms");
        AP_HAL::now_ms = 2001;
        c.takeoff_check();
        check(c.motors->blocked && c.messages.warnings == 1, "blocked CPU warning after 2000 ms");
        check(std::strstr(c.messages.last, "CPU overload") != nullptr, "warning identifies CPU overload");
        AP_HAL::now_ms = 4001;
        c.takeoff_check();
        check(c.messages.warnings == 1, "CPU warning is rate limited");
        AP_HAL::now_ms = 4002;
        c.takeoff_check();
        check(c.messages.warnings == 2, "CPU warning repeats after interval");
    }
#if HAL_WITH_ESC_TELEM
    for (bool esc_ok : {false, true}) {
        Copter c;
        test_util = TestUtil{};
        c.esc_ok = esc_ok;
        c.takeoff_check();
        check(c.motors->blocked == !esc_ok && c.esc_calls == 1, "ESC RPM result remains a release gate");
    }
#endif
#endif
    std::printf("telem=%d frame=%d: %u/%u passed\n", HAL_WITH_ESC_TELEM, FRAME_CONFIG, checks - failures, checks);
    return failures ? 1 : 0;
}
