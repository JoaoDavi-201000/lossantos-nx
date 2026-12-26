"""Build private TU27 overrides from the owner's local ReXGlue output."""
from pathlib import Path
import hashlib
import json
import sys
from xml.etree import ElementTree
from pause_graphics_native_xml import apply

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / 'tools/overrides'
GUEST = ROOT / 'gtav/generated/default'
LOCAL = ROOT / 'gtav/.local'
ASSETS = ROOT / 'gtav/assets'
HASHES = {
    'default.xex': 'f0ca93fbe6b3dfbf50c026e0d77a71e8294b13a5a775af1b6a64f07b0fc10a3d',
    'default.xexp': '8bfab1ee027a16d2df9f6519277e2b50153b4fcd20e3988d7f0d9592e06e1a44',
}


def check(data, expected, name):
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f'{name}: unexpected SHA-256. Verify TU27 inputs and pinned codegen.')


def convert(raw, recipe, name):
    check(raw, recipe['input'], name)
    lines = raw.decode().splitlines(keepends=True)
    result = []
    pos = 0
    for start, count, replacements in recipe['edits']:
        if not pos <= start <= start + count <= len(lines):
            raise ValueError(f'{name}: invalid range')
        result.extend(lines[pos:start])
        pos = start + count
        for item in replacements:
            if isinstance(item, int):
                result.append(lines[item])
            elif isinstance(item, list):
                number, left, middle, right = item
                line = lines[number]
                result.append(line[:left] + middle + (line[-right:] if right else ''))
            elif isinstance(item, dict):
                # Inline a body from another local unit. No guest body in the recipe.
                other = (GUEST / item['from']).read_bytes().decode().splitlines(keepends=True)
                a = item['start']
                result.extend(other[a:a + item['count']])
            else:
                result.append(item)
    result.extend(lines[pos:])
    output = ''.join(result).encode()
    check(output, recipe['output'], name + ' (output)')
    return output


def write(path, payload):
    if not path.is_file() or path.read_bytes() != payload:
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(path.suffix + '.tmp')
        tmp.write_bytes(payload)
        tmp.replace(path)


def main():
    for name, digest in HASHES.items():
        check((ASSETS / name).read_bytes(), digest, name)
    if sys.argv[1:] == ['--inputs']:
        dest = GUEST / 'codegen.partition.json'
        plan = (DATA / 'partition.json').read_bytes()
        if dest.exists() and json.loads(dest.read_bytes()) != json.loads(plan):
            raise ValueError('Different partition found. Move gtav/generated aside, then rerun --inputs.')
        write(dest, plan)
        print('TU27 executable and update verified. Partition ready for codegen.')
        return
    xml = apply((ASSETS / 'pausemenu.xml').read_bytes())
    menu = convert(xml, json.loads((DATA / 'menu.json').read_text()), 'pausemenu.xml')
    ElementTree.fromstring(menu)
    units = json.loads((DATA / 'units.json').read_text())
    if set(p.name for p in GUEST.glob('gtav_recomp.*.cpp')) != set(units):
        raise ValueError('Run codegen with the included manifest. Expected 388 TU27 units.')
    for name, spec in units.items():
        check((GUEST / name).read_bytes(), spec['input'], name)
    dest = LOCAL / 'units'
    names = []
    for name, spec in units.items():
        if 'edits' in spec:
            write(dest / name, convert((GUEST / name).read_bytes(), spec, name))
            names.append(name)
    write(LOCAL / 'data/game/jjmenu/pausemenu.xml', menu)
    write(dest / 'sources.cmake', ('set(LSNX_REPLACEMENTS\n  ' + '\n  '.join(names) + '\n)\n').encode())
    print(f'TU27: {len(units)} verified, {len(names)} adapted, pausemenu.xml verified.')


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError) as err:
        raise SystemExit(str(err)) from err
