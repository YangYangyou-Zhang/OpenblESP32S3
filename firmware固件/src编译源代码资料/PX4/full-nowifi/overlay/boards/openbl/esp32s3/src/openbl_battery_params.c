#include <px4_platform_common/param.h>

/**
 * Battery pack voltage divider
 *
 * Ratio between the battery pack voltage and the calibrated voltage measured
 * at the ADC pin (GPIO2/ADC1). The default 11.0 matches the on-board 10k/1k
 * divider. Change this to calibrate the reported pack voltage against a
 * multimeter; the value is read at 1 Hz and does not require a reboot.
 *
 * @min 1
 * @max 30
 * @decimal 3
 * @increment 0.01
 * @group Openbl Battery
 */
PARAM_DEFINE_FLOAT(BAT1_V_DIV, 11.0f);

/**
 * Battery pack voltage offset
 *
 * Added after the divider scaling, in volts. Use a small positive or negative
 * value to correct a constant error that the divider alone cannot remove.
 *
 * @min -5
 * @max 5
 * @decimal 3
 * @increment 0.01
 * @unit V
 * @group Openbl Battery
 */
PARAM_DEFINE_FLOAT(BAT1_V_OFFSET, 0.0f);
