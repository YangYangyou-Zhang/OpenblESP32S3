#pragma once

#include "openbl_wifi_profile.h"

int ow_read_link_params(ow_link_params &link);
// The monitor is started only from rcS/UART, never lazily by a MAVLink shell.
int ow_control_boot();
// Cover the whole interactive command, including SAVE and its printed reply.
void ow_control_input(bool active);
int ow_control_load(ow_profile &profile, int &committed);
int ow_control_save(const ow_profile &profile);
// Zero means queued, not completed. The monitor reports the eventual result.
int ow_control_forget();
bool ow_control_forget_pending();
int ow_control_off();
int ow_control_error();
