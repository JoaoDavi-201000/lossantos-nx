#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
export PATH="$DEVKITPRO/tools/bin:$DEVKITPRO/devkitA64/bin:$PATH"
: "${GTAV_NATIVE_SHADERS:=$PWD/build/mac/native_shaders}"
: "${LOSSANTOS_LSFG_ROOT:=OFF}"
: "${LSNX_PORTLIBS:=$DEVKITPRO/portlibs/switch}"
: "${JOBS:=2}"
test -f gtav/generated/rexglue.cmake || { echo 'Run ReXGlue codegen first.' >&2; exit 1; }
test -f gtav/src/native/winter30/generated.h || { echo 'Prepare local shaders first.' >&2; exit 1; }
test -f "$GTAV_NATIVE_SHADERS/native_blit_shaders.h" || { echo 'Run tools/native_shaders.py first.' >&2; exit 1; }
test -f "$LSNX_PORTLIBS/include/zstd.h" || { echo 'Missing Switch zstd. Check LSNX_PORTLIBS.' >&2; exit 1; }
python3 tools/prepare.py
cmake -S gtav -B build/nx -G Ninja -DCMAKE_BUILD_TYPE=Release \
 -DCMAKE_TOOLCHAIN_FILE="$PWD/tools/switch/cmake/switch-devkitA64.cmake" \
 -DDEVKITPRO="$DEVKITPRO" -DREXSDK_DIR="$PWD/sdk" -DREXGLUE_BUILD_TESTS=OFF \
 -DGTAV_PREBUILT_NATIVE_SHADERS="$GTAV_NATIVE_SHADERS" -DGTAV_PGO=OFF \
 -DGTAV_SWITCH_LTO=OFF -DREXGLUE_SWITCH_CODE_BLOCKS=ON -DREXGLUE_SWITCH_MALLOC_CACHE=ON \
 -DGTAV_PLAIN_GUEST_MEMORY=ON -DGTAV_DCBT_PREFETCH_MODE=2 -DGTAV_TEST_SCREENSHOTS=ON \
 -DLOSSANTOS_LSFG_ROOT="$LOSSANTOS_LSFG_ROOT" -DLSNX_PORTLIBS="$LSNX_PORTLIBS" \
 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if [[ "${1:-}" != --configure ]]; then
  cmake --build build/nx -j "$JOBS" --target gtav
fi
