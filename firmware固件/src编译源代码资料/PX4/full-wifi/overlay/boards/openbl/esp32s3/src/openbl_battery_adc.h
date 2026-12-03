#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Pack-voltage sense on GPIO2 (ADC1 channel 1, 11:1 divider).
 *
 * The driver is initialized and registered once; the path is then reopened if
 * its descriptor became invalid (for example when the shell that opened it
 * ended). Returns 0 when the path is usable, a negative errno otherwise.
 */
int openbl_battery_adc_init(void);

/* Calibrated voltage at the ADC pin in millivolts, or UINT32_MAX when the
 * sense path is not available. The caller applies the external divider.
 */
uint32_t openbl_battery_adc_mv(void);

/* Last-attempt diagnostics for the local console; no secret data is involved.
 * read_errno is only meaningful when read_result is negative.
 */
struct openbl_battery_diag_s {
	int init;
	int open_result;
	int trigger;
	int read_result;
	int read_errno;
	int channel;
	int32_t data;
};

void openbl_battery_adc_diag(struct openbl_battery_diag_s *out);

#ifdef __cplusplus
}
#endif
