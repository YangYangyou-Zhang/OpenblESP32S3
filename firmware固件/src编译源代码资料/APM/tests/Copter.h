// Minimal host test doubles. Not a firmware header; never install in ArduCopter.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdarg>

#define MULTICOPTER_FRAME 1
#define HELI_FRAME 2
#define MAV_SEVERITY_CRITICAL 2

namespace AP_HAL {
extern uint32_t now_ms;
inline uint32_t millis() { return now_ms; }
}

struct TestMotors {
    bool blocked = true;
    unsigned changes = 0;
    bool get_spoolup_block() const { return blocked; }
    void set_spoolup_block(bool value) { blocked = value; ++changes; }
};

struct TestUtil {
    bool supported = false;
    float average = 0, peak = 0;
    unsigned calls = 0;
    bool get_system_load(float &a, float &p) {
        ++calls;
        a = average;
        p = peak;
        return supported;
    }
};
struct TestHAL { TestUtil *util; };
extern TestHAL hal;

struct TestGCS {
    unsigned warnings = 0;
    char last[160] = {};
    void send_text(int, const char *format, ...) {
        ++warnings;
        va_list args;
        va_start(args, format);
        vsnprintf(last, sizeof(last), format, args);
        va_end(args);
    }
};

struct Copter {
    TestMotors motor_storage;
    TestMotors *motors = &motor_storage;
    struct { bool land_complete = true; } ap;
    uint32_t takeoff_check_warning_ms = 0;
    TestGCS messages;
#if HAL_WITH_ESC_TELEM && FRAME_CONFIG != HELI_FRAME
    struct { uint32_t warning_ms = 0; } takeoff_check_state;
    struct { int16_t takeoff_rpm_min = 300, takeoff_rpm_max = 900; } g2;
    bool esc_ok = true;
    unsigned esc_calls = 0;
    bool motors_takeoff_check(float minimum, float maximum) {
        ++esc_calls;
        if (minimum != g2.takeoff_rpm_min || maximum != g2.takeoff_rpm_max) {
            return false;
        }
        return esc_ok;
    }
#endif
    TestGCS &gcs() { return messages; }
    void takeoff_check();
};
