#pragma once

#include "openbl_wifi_profile.h"

const char *ow_mode_name(enum ow_mode mode);
int ow_network_start(const ow_profile &profile);
int ow_network_stop();
const char *ow_network_status();
int ow_network_error();
bool ow_network_ap_timed_out();
unsigned ow_network_ap_timeouts();
