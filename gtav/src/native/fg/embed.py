"""Create a build-only header from a locally prepared LSFG cache. Never loads the DLL."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
from struct import unpack_from
from tempfile import NamedTemporaryFile
import zlib

MODES = ("Performance", "Quality")
HEADER, ENTRY = 168, 96  # lsfg/common/cache_format.hpp, ABI v2

def checked(path):
    if not path.is_file() or not 0 < path.stat().st_size <= 16 * 1024**2:
        raise ValueError(f"missing or invalid LSFG file {path.name}")
    return path.read_bytes()

def collect(root):
    pin = root / "source.sha256"
    digest = bytes.fromhex(pin.read_text().strip()) if pin.exists() else None
    result = []
    for index, name in enumerate(MODES):
        directory = root / name
        manifest = checked(directory / "manifest.bin")
        if len(manifest) < HEADER or manifest[:8] != b"LSFG\x02\0\0\0":
            raise ValueError("unexpected LSFG ABI")
        if digest is None:
            digest = manifest[8:40]
        if digest != manifest[8:40]:
            raise ValueError("LSFG DLL fingerprint mismatch")
        precision, options, count = unpack_from("<III", manifest, 112)
        if (precision, options, count) != (1, 1-index, 25):
            raise ValueError(f"unexpected LSFG settings in {name}")
        if (len(manifest) < HEADER+count*ENTRY or
                zlib.crc32(manifest[HEADER:]) != unpack_from("<I", manifest, 160)[0]):
            raise ValueError(f"LSFG manifest integrity failure in {name}")
        files = [manifest]
        for i in range(count):
            data = checked(directory / f"{i:02}.dksh")
            off = HEADER + i * ENTRY
            if (data[:4] != b"DKSH" or len(data) != unpack_from("<I", manifest, off+8)[0]
                    or sha256(data).digest() != manifest[off+16:off+48]):
                raise ValueError(f"LSFG integrity failure in {name}/{i:02}.dksh")
            files.append(data)
        result.append(files)
    return result

def generate(root, output):
    sets = collect(root) if root else []
    lines = ["// Generated local resources. Keep out of source distributions.",
             "namespace lsfg::cache::local {",
             "inline constexpr unsigned mask = %du;" % (6 if sets else 0)]
    for mode, files in enumerate(sets, 1):
        suffixes = []
        for index, data in enumerate(files):
            identifier = f"m{mode}_{index}"
            lines.append(f"static constexpr std::uint8_t {identifier}[] = {{")
            for pos in range(0,len(data),48):
                lines.append(",".join(map(str,data[pos:pos+48]))+",")
            lines.append("};")
            suffixes.append(identifier)
        lines.append(f"static constexpr std::span<const std::uint8_t> mode{mode}[] = {{"+",".join(suffixes)+"};")
    lines.append("static std::span<const std::uint8_t> get(unsigned mode, unsigned file) {")
    if sets:
        lines += [" if (mode==1 && file<std::size(mode1)) return mode1[file];",
                  " if (mode==2 && file<std::size(mode2)) return mode2[file];"]
    else:
        lines.append(" (void)mode; (void)file;")
    lines += [" return {};","}","}"]
    content = ("\n".join(lines)+"\n").encode()
    output.parent.mkdir(parents=True,exist_ok=True)
    if not output.exists() or output.read_bytes()!=content:
        with NamedTemporaryFile(dir=output.parent,delete=False) as f:
            f.write(content)
        os.replace(f.name, output)
    print("LSFG: local Performance + Quality embedded" if sets else "LSFG: external SD caches only")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("output", type=Path)
    p.add_argument("--root", default=os.getenv("LOSSANTOS_LSFG_ROOT","AUTO"))
    args=p.parse_args()
    if args.root=="AUTO":
        local=Path(__file__).resolve().parents[5]/".private"/"lsfg"
        root=local if local.exists() else None
    elif args.root=="OFF":
        root=None
    elif args.root.strip():
        root=Path(args.root).resolve()
    else:
        p.error("specify AUTO, OFF or a prepared LSFG directory")
    generate(root,args.output)
