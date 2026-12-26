"""Rebuild only the port's own shaders. No game or LSFG files are read."""
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
NATIVE = ROOT / 'gtav/src/native'
SOURCES = NATIVE / 'shaders'
STAGES = {'vert': 0, 'geom': 3, 'frag': 4, 'comp': 5}


def headers():
    out = ROOT / 'build/mac/native_shaders'
    out.mkdir(parents=True, exist_ok=True)
    cmake = (ROOT / 'gtav/CMakeLists.txt').read_text()
    commands = re.findall(r'COMMAND \$\{GTAV_DXC\}\s+(-T [^\n]+)\s+-Fh \$\{GTAV_NATIVE_SHADER_DIR\}/(\w+\.h) \$\{GTAV_(\w+)_HLSL\}', cmake)
    if len(commands) != 13:
        raise ValueError('Expected 13 DXC commands in CMakeLists.txt')
    includes = ['#pragma once']
    for opts, name, source in commands:
        path = SOURCES / ('native_' + source.lower() + '.hlsl')
        subprocess.run([os.environ.get('DXC', 'dxc'), *opts.split(), '-Fh', out/name, path], check=True)
        includes.append(f'#include "{name}"')
    (out/'native_blit_shaders.h').write_text('\n'.join(includes) + '\n')


def main():
    uam = os.environ.get('UAM', '/opt/devkitpro/tools/bin/uam')
    dk = ROOT / 'build/deko3d/dk'
    dk.mkdir(parents=True, exist_ok=True)
    blobs = {}
    with tempfile.TemporaryDirectory() as directory:
        for path in sorted((SOURCES/'deko3d').glob('native_*')):
            stage = path.suffix[1:]
            target = Path(directory)/'tmp.dksh'
            subprocess.run([uam, '-s', stage, '-o', target, path], check=True)
            data = target.read_bytes()
            if not data.startswith(b'DKSH'):
                raise ValueError(path)
            glsl = path.read_bytes()
            name = path.stem + '.spv'
            blobs[name] = struct.pack('<4I', 0x334B4442, STAGES[stage], len(glsl), len(data)) + glsl + data
            (dk/name).write_bytes(blobs[name])
        if len(blobs) != 25:
            raise ValueError('Incomplete native shader set')
        offset = 8 + 52 * len(blobs)
        index = bytearray()
        for name, data in blobs.items():
            index.extend(struct.pack('<44sII', name.encode(), offset, len(data)))
            offset += len(data)
        local = Path(directory)/'native.pack'
        local.write_bytes(struct.pack('<4sI', b'GDKP', len(blobs)) + index + b''.join(blobs.values()))
        subprocess.run([sys.executable, NATIVE/'winter30/build.py', local], check=True)
    subprocess.run([sys.executable, NATIVE/'filters11/compile.py'], check=True)
    headers()
    print('25 native shaders and 14 headers prepared. Game shaders are separate.')


if __name__ == '__main__':
    main()
