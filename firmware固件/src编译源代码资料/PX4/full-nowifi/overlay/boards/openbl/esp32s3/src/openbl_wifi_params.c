#include <px4_platform_common/param.h>

/**
 * WiFi operating mode
 *
 * Applies automatically after one second without further WiFi parameter changes.
 * Set credentials with openbl_wifi config in the MAVLink Console before enabling.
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
 * Start the WiFi access point at boot
 *
 * Starts AP at boot even if the last session used STA. Uses saved AP settings
 * or the factory AP profile. When disabled, a saved STA mode can still start
 * at boot. WIFI_MODE selects the active mode during a session.
 *
 * @boolean
 * @group Openbl WiFi
 */
PARAM_DEFINE_INT32(WIFI_AP_AUTO, 1);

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
 * In STA mode all zero selects broadcast discovery. Otherwise use an on-link
 * unicast address. AP mode sends to its DHCP lease, 172.29.247.2 by default.
 * To select another AP lease, enter 172.29.247.2 through 172.29.247.254.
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
