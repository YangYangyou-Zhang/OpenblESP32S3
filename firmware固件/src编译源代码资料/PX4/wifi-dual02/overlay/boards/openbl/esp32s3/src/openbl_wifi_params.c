#include <px4_platform_common/param.h>

/**
 * WiFi operating mode
 *
 * Applies automatically after one second without further WiFi parameter changes.
 * Set credentials with openbl_wifi config in the MAVLink Console before enabling.
 * This bench target has no arming or actuator outputs.
 *
 * @value 0 OFF
 * @value 1 STA
 * @value 2 AP
 * @min 0
 * @max 2
 * @group Openbl WiFi
 */
PARAM_DEFINE_INT32(WIFI_MODE, 0);

/**
 * WiFi MAVLink local UDP port
 *
 * Ports 67 and 68 are reserved for DHCP and fall back to 14556.
 * Changes automatically restart only the WiFi link, not USB MAVLink.
 *
 * @min 1
 * @max 65535
 * @group Openbl WiFi
 */
PARAM_DEFINE_INT32(WIFI_LPORT, 14556);

/**
 * WiFi ground station UDP port
 *
 * Ports 67 and 68 are reserved for DHCP and fall back to 14550.
 *
 * @min 1
 * @max 65535
 * @group Openbl WiFi
 */
PARAM_DEFINE_INT32(WIFI_RPORT, 14550);

/**
 * WiFi ground station IPv4 first octet
 *
 * WIFI_IP0..3 all zero selects broadcast discovery. Otherwise use an on-link
 * unicast address. AP network is 172.29.247.0/24, board address is .1.
 *
 * @min 0
 * @max 255
 * @group Openbl WiFi
 */
PARAM_DEFINE_INT32(WIFI_IP0, 0);

/**
 * WiFi ground station IPv4 second octet
 *
 * @min 0
 * @max 255
 * @group Openbl WiFi
 */
PARAM_DEFINE_INT32(WIFI_IP1, 0);

/**
 * WiFi ground station IPv4 third octet
 *
 * @min 0
 * @max 255
 * @group Openbl WiFi
 */
PARAM_DEFINE_INT32(WIFI_IP2, 0);

/**
 * WiFi ground station IPv4 fourth octet
 *
 * @min 0
 * @max 255
 * @group Openbl WiFi
 */
PARAM_DEFINE_INT32(WIFI_IP3, 0);
