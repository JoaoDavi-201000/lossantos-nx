#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 tools/prepare.py --inputs
if [[ -z "${REXGLUE:-}" ]]; then
    CC="${CC:-clang}" CXX="${CXX:-clang++}" cmake -S sdk -B build/host -G Ninja \
        -DREXGLUE_BUILD_TESTS=OFF -DCMAKE_BUILD_TYPE=Release -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_X11=OFF -DSDL_WAYLAND=OFF
    cmake --build build/host --target rexglue -j "${JOBS:-2}"
    REXGLUE="$(find "$PWD/sdk/out" -type f -name rexglue -executable -print -quit)"
fi
if [[ ! -x "$REXGLUE" ]]; then echo 'Set REXGLUE to a compatible SDK executable.' >&2; exit 1; fi
REXGLUE="$(realpath "$REXGLUE")"
(cd gtav && "$REXGLUE" --force codegen gtav_manifest.toml)
python3 tools/prepare.py
