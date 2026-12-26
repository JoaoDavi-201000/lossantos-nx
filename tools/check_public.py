"""Check the release manifest and reject unlisted or private files in the clean export."""
from pathlib import Path
import hashlib
import json
import re
import sys
import tomllib

ROOT = Path(__file__).resolve().parents[1]
INDEX = 'SHA256SUMS'
BLOCK = set('dll exe iso xex xexp rpf dat sav cfg zip 7z nro nsp nacp elf o a lib dxil spv dksh bin key keys gcda gcno profraw pack log jpg jpeg png mp4'.split())
PRIVATE = {'.private', '.local', 'assets', 'generated', 'lsfg-private', 'shader_cache', 'saves', 'logs'}
BAD_NAMES = {'lsfg_local.inc', 'lsfgprep-bundle.js', 'pausemenu.xml', 'generated.h', 'credentials.env', '.env'}
MARKERS = [re.compile(rb'/(?:home|Users)/[\w.-]+/'), re.compile(rb'(?i)[a-z]:[\\/]+users[\\/]+[\w.-]+[\\/]'),
           re.compile(rb'-----BEGIN (?:RSA |OPENSSH |EC )?PRIVATE KEY-----')]


def audit():
    actual = {}
    problems = []
    for path in sorted(ROOT.rglob('*')):
        key = path.relative_to(ROOT)
        if key.parts[0] == '.git' or key.as_posix() == INDEX:
            continue
        if path.is_symlink():
            problems.append(f'link: {key}')
            continue
        if not path.is_file():
            continue
        data = path.read_bytes()
        # The single repository branding PNG is not a game asset.
        if key.as_posix() == "Los_Santos_NX.png":
            if not data.startswith(bytes.fromhex("89504e470d0a1a0a")):
                problems.append(f"invalid branding PNG: {key}")
            actual[key.as_posix()] = hashlib.sha256(data).hexdigest()
            continue
        if (path.suffix.lower()[1:] in BLOCK or path.name.lower() in BAD_NAMES or
            key.parts[0] in {'build', 'out', 'data', 'dist'} or
            PRIVATE.intersection(p.lower() for p in key.parts) or
            path.name.startswith(('gtav_recomp.', 'gtav_register.', 'gtav_init.')) or
            b'\0' in data[:2048] or any(r.search(data) for r in MARKERS)):
            problems.append(f'review: {key}')
        actual[key.as_posix()] = hashlib.sha256(data).hexdigest()
    expected = {}
    for line in (ROOT/INDEX).read_text(encoding='utf-8').splitlines():
        digest, name = line.split('  ', 1)
        expected[name] = digest
    for name in sorted(set(expected) | set(actual)):
        if actual.get(name) != expected.get(name):
            problems.append(f'missing, added or changed: {name}')
    for name in ('Performance', 'Equilibrio', 'Qualidade'):
        settings = tomllib.loads((ROOT/'perfis'/f'{name}.toml').read_text(encoding='utf-8'))
        if len(settings) != 256 or settings['gtav_lsfg_mode'] not in (0, 1, 2):
            problems.append('unexpected profile: ' + name)
    units = json.loads((ROOT/'tools/overrides/units.json').read_bytes())
    if len(units) != 388 or sum('edits' in unit for unit in units.values()) != 92:
        problems.append('TU27 recipe incomplete')
    if problems:
        print('\n'.join(problems[:20]), file=sys.stderr)
        raise SystemExit(f'{len(problems)} issue(s). Use a clean extraction before setup.')
    print(f'{len(actual)} files verified. 3 profiles. 388 TU27 units, 92 overrides.')


if __name__ == '__main__':
    audit()
