"""Prepare only public and synthetic inputs for the existing AX_SAMPLES tests."""
from pathlib import Path
from shutil import copyfile

build = Path("build")
samples = build / "samples"
samples.mkdir()
(build / "checks").mkdir()
(build / "pictures").mkdir()
copyfile("examples/nightwave-source.png", build / "pictures/nightwave-source.png")
for path in Path("examples").glob("*.ans"):
    copyfile(path, samples / path.name)

# Same synthetic blink and menu fixtures as the portable Mac test.
rows = [b"."] * 22
rows[0] = b"\x1b[5m" + b"A" * 60 + b"\x1b[0m"
rows[1] = b"\x1b[5m" + b"B" * 55 + b"\x1b[0m"
rows[18] = b"     \x1b[5m\xfa\x1b[0m\xfe"
(samples / "welcome.ans").write_bytes(b"\r\n".join(rows))
copyfile(samples / "switchboard.ans", samples / "MAIN999.CLR.ans")
