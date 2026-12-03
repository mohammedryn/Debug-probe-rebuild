#!/bin/sh
set -eu
root=${1:?Usage: build-stock-pico-w.sh NEW_DIRECTORY}
test ! -e "$root"
: "${PICO_SDK_PATH:?Set PICO_SDK_PATH to the same SDK used for ARGUS}"
mkdir -p "$root"
root=$(cd "$root" && pwd)
git clone --quiet --depth 1 --branch debugprobe-v2.3.1 \
    https://github.com/raspberrypi/debugprobe.git "$root/source"
git -C "$root/source" submodule update --init --depth 1 freertos
file="$root/source/CMakeLists.txt"
sed -i 's/if (PICO_BOARD STREQUAL "pico")/if (PICO_BOARD STREQUAL "pico" OR PICO_BOARD STREQUAL "pico_w")/' "$file"
sed -i '/pico_set_binary_type/i set_target_properties(debugprobe PROPERTIES LINKER_LANGUAGE C)\ntarget_link_libraries(debugprobe PRIVATE m)' "$file"
file="$root/source/include/board_pico_config.h"
sed -i '/^#define PROBE_USB_CONNECTED_LED 25/i #ifndef RASPBERRYPI_PICO_W' "$file"
sed -i '/^#define PROBE_USB_CONNECTED_LED 25/a #endif' "$file"
git -C "$root/source" diff > "$root/board-and-link.patch"
shift
cmake -S "$root/source" -B "$root/build" -G Ninja -DDEBUG_ON_PICO=ON -DPICO_BOARD=pico_w "$@"
cmake --build "$root/build"
