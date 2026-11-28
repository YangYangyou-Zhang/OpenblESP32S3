#!/usr/bin/env bash
# Run from a disposable ArduPilot 97775f82 source tree with its pinned modules.
# The board files and patches must already have been installed; see README.md.
set -euo pipefail
: "${IDF_PATH:?Activate the ESP-IDF 5.3.1 environment first}"
test -f libraries/AP_HAL_ESP32/hwdef/esp32s3Openbl/hwdef.dat
test -f openbl/spoolfix1-extra-hwdef.dat
python3 ./waf configure --board=esp32s3Openbl --no-submodule-update \
    --extra-hwdef=openbl/spoolfix1-extra-hwdef.dat
python3 ./waf copter -j "${JOBS:-8}"
# No upload, erase, parameter reset or serial-port access occurs here.
