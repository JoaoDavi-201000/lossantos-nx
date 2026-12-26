#!/usr/bin/env bash
# Inputs come from a private, compatible shader dump, never from this repository.
set -euo pipefail
cd "$(dirname "$0")/.."
export JOBS="${JOBS:-2}"
[[ -n "$(find build/mac/shader_cache -maxdepth 1 -type f \( -name 'vs_*.bin' -o -name 'ps_*.bin' \) -print -quit)" ]] || {
  echo "Supply your own shader_cache/*.bin in build/mac/shader_cache." >&2
  exit 1
}
export CC="${CC:-clang}" CXX="${CXX:-clang++}"
: "${DXC:=$PWD/thirdparty/XenosRecomp/thirdparty/dxc-bin/bin/x64/dxc-linux}"
: "${UAM:=$PWD/build/uam-renut/b/uam}"
export DXC UAM
export LD_LIBRARY_PATH="$PWD/thirdparty/XenosRecomp/thirdparty/dxc-bin/lib/x64:${LD_LIBRARY_PATH:-}"
[[ -x "$DXC" && -x "$UAM" ]] || { echo 'Set DXC and UAM to Linux host executables.' >&2; exit 1; }
cmake -S thirdparty/XenosRecomp -B build/xenos -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/xenos -j "$JOBS" --target XenosRecomp
mkdir -p build/mac/tools
cp build/xenos/XenosRecomp/XenosRecomp thirdparty/XenosRecomp/XenosRecomp/shader_common.h build/mac/tools/
ln -sfn "$(realpath "$DXC")" build/mac/tools/dxc
python3 tools/mac/shader_census.py
LSNX_GAME_ONLY=1 python3 tools/switch/deko3d_shaders.py
python3 tools/native_shaders.py
python3 tools/switch/deko3d_pack.py
