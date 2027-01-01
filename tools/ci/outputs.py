"""Verify Studio smoke-test outputs and compare their hashes across runners."""
import hashlib
import json
from pathlib import Path
import sys

BUILD = Path("build")
CHECKS = BUILD / "checks"
TARGETS = ("Linux-x64", "Windows-x86", "Windows-x64", "FreeBSD-amd64", "macOS-arm64")
SAMPLES = "castle chrome computer dos nightwave orbital skyline switchboard".split()


def record():
    for stem in SAMPLES:
        for suffix in ("", "-enhanced", "-256"):
            name = stem + suffix + ".ans"
            if (CHECKS / "examples" / name).read_bytes() != (Path("examples") / name).read_bytes():
                raise SystemExit(f"Example differs from the checked-in version: {name}")

    hashes = {}
    for folder, pattern, count in (("gallery", "*.ans", 180),
                                   ("gallery", "*.cells", 180),
                                   ("quality", "*.ans", 108)):
        files = sorted((CHECKS / folder).glob(pattern))
        if len(files) != count:
            raise SystemExit(f"{folder}/{pattern}: expected {count} files, found {len(files)}")
        for path in files:
            data = path.read_bytes()
            if not data:
                raise SystemExit(f"Empty file: {path}")
            hashes[path.relative_to(CHECKS).as_posix()] = hashlib.sha256(data).hexdigest()
    mixed = CHECKS / "cterm-mixed.ans"
    data = mixed.read_bytes()
    for code in (b"\x1b[1;255;0;32t", b"\x1b[0;3;9;127t", b"1;31"):
        if code not in data:
            raise SystemExit(f"Missing color code {code!r} in {mixed}")
    hashes[mixed.name] = hashlib.sha256(data).hexdigest()
    (BUILD / "outputs.json").write_text(json.dumps(hashes, indent=2), encoding="ascii")
    print(f"Verified 24 example files and hashed {len(hashes)} outputs")


def compare():
    def read(target):
        path = BUILD / "results" / ("outputs-" + target) / "outputs.json"
        data = json.loads(path.read_text(encoding="ascii"))
        if len(data) != 469:
            raise SystemExit(f"Incomplete results for {target}")
        return data

    reference = read(TARGETS[0])
    failed = False
    for target in TARGETS[1:]:
        actual = read(target)
        differences = sorted(name for name in reference.keys() | actual.keys()
                             if reference.get(name) != actual.get(name))
        print(f"{target} vs {TARGETS[0]}: {len(differences)} differences")
        if differences:
            failed = True
            print("\n".join(differences[:10]))
    if failed:
        raise SystemExit("Conversion output differs across platforms")
    print(f"All five builds agree on {len(reference)} outputs")


if __name__ == "__main__":
    {"record": record, "compare": compare}[sys.argv[1]]()
