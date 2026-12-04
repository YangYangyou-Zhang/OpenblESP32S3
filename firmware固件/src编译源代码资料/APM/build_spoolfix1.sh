#!/usr/bin/env bash
# Run from a disposable, pinned ArduPilot source tree with its dependencies.
# Install the board files and patches before running this script.
set -euo pipefail
: "${IDF_PATH:?Activate the ESP-IDF 5.3.1 environment first}"
extra_hwdef=${1:-openbl/spoolfix1-extra-hwdef.dat}
test -f libraries/AP_HAL_ESP32/hwdef/esp32s3Openbl/hwdef.dat
test -f "$extra_hwdef"
python3 ./waf configure --board=esp32s3Openbl --no-submodule-update \
    --extra-hwdef="$extra_hwdef"
jobs=${JOBS:-8}
CMAKE_BUILD_PARALLEL_LEVEL="$jobs" python3 ./waf copter -j "$jobs"
# No upload, erase, parameter reset or serial-port access occurs here.
