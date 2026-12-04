#!/usr/bin/env bash
set -euo pipefail

: "${IDF_PATH:?Activate a private copy of ESP-IDF 5.3.1 first}"
source_dir=$(realpath "${1:?Usage: bash build.sh ARDUPILOT_SOURCE_DIR [usb-r1|i2c-r2|i2c-r3]}")
variant=${2:-usb-r1}
case "$variant" in
    usb-r1|i2c-r2|i2c-r3) ;;
    *) printf 'Unknown build variant: %s\n' "$variant" >&2; exit 2 ;;
esac
interfaces_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
apm_dir=$(cd -- "$interfaces_dir/../../.." && pwd)

check_revision() {
    local tree=$1 expected=$2 actual
    if [[ -e "$tree/.git" ]]; then
        actual=$(git -C "$tree" rev-parse HEAD)
    else
        actual=$(<"$tree/.git-revision")
    fi
    if [[ "$actual" != "$expected" ]]; then
        printf 'Expected %s at %s, got %s\n' "$expected" "$tree" "$actual" >&2
        return 1
    fi
}

apply_patch() {
    local tree=$1 patch_file=$2
    if git -C "$tree" apply --reverse --check "$patch_file" 2>/dev/null; then
        return
    fi
    git -C "$tree" apply --check "$patch_file"
    git -C "$tree" apply "$patch_file"
}

check_revision "$source_dir" d9c5097c3d8333435712ffed86bca8ce00c4bb46
check_revision "$IDF_PATH" cc3203dc4f087ab41b434afff1ed7520c6d90993

# A verified source export has no Git metadata for IDF's version descriptor.
if [[ ! -e "$IDF_PATH/.git" && ! -e "$IDF_PATH/version.txt" ]]; then
    printf '%s\n' 'v5.3.1-cc3203dc4f' > "$IDF_PATH/version.txt"
fi

apply_patch "$source_dir" "$apm_dir/patches/0001-Copter-clear-spoolup-block-without-esc-telem.patch"
apply_patch "$source_dir" "$apm_dir/patches/0002-Motors-preserve-board-brushed-default.patch"
if [[ ! -e "$source_dir/.git" ]]; then
    apply_patch "$source_dir" "$apm_dir/patches/0003-Waf-build-from-exported-revision.patch"
fi
apply_patch "$source_dir" "$interfaces_dir/ardupilot.patch"
apply_patch "$IDF_PATH" "$interfaces_dir/esp-idf.patch"

board_dir="$source_dir/libraries/AP_HAL_ESP32/hwdef/esp32s3Openbl"
mkdir -p -- "$board_dir" "$source_dir/openbl"
cp -- "$apm_dir/esp32s3Openbl/hwdef.dat" "$apm_dir/esp32s3Openbl/defaults.parm" "$board_dir/"
cp -- "$interfaces_dir/sdkconfig.defaults" "$board_dir/"
cp -- "$interfaces_dir/extra-hwdef.dat" "$source_dir/openbl/extra-hwdef.dat"
extra_hwdef=openbl/extra-hwdef.dat
if [[ "$variant" != usb-r1 ]]; then
    apply_patch "$source_dir" "$interfaces_dir/i2c-r2/ardupilot.patch"
    mkdir -p -- "$source_dir/openbl/i2c-r2"
    extra_hwdef=openbl/i2c-r2/extra-hwdef.dat
    cp -- "$interfaces_dir/i2c-r2/extra-hwdef.dat" "$source_dir/$extra_hwdef"
fi
if [[ "$variant" == i2c-r3 ]]; then
    apply_patch "$source_dir" "$interfaces_dir/i2c-r3/board.patch"
    mkdir -p -- "$source_dir/openbl/i2c-r3"
    extra_hwdef=openbl/i2c-r3/extra-hwdef.dat
    cp -- "$interfaces_dir/i2c-r3/extra-hwdef.dat" "$source_dir/$extra_hwdef"
fi

cd -- "$source_dir"
bash "$apm_dir/build_spoolfix1.sh" "$extra_hwdef"
