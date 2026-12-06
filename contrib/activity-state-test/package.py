"""Package the actual ARM64 release binary in the official custom UI format."""
import argparse
import datetime
import hashlib
import io
import json
import pathlib
import re
import struct
import tarfile

parser = argparse.ArgumentParser()
parser.add_argument("--binary", type=pathlib.Path, required=True)
parser.add_argument("--version", required=True)
parser.add_argument("--out", type=pathlib.Path, required=True)
args = parser.parse_args()
if not re.fullmatch(r"0\.88\.0-test\.[1-9][0-9]*(?:\.[1-9][0-9]*)?", args.version):
    parser.error("Expected a unique 0.88.0-test.N[.attempt] version")
binary = args.binary.resolve(strict=True)
with binary.open("rb") as f:
    header = f.read(64)
    ident = header[:6]
    if len(header) != 64 or ident != b"\x7fELF\x02\x01" or struct.unpack_from("<H", header, 18)[0] != 183:
        parser.error("Not a little-endian ARM64 ELF executable")
    if struct.unpack_from("<H", header, 16)[0] not in (2, 3):
        parser.error("Not an executable ELF")
    if binary.stat().st_size < 1024 * 1024:
        parser.error("Unexpectedly small UI binary")
release = {
    "name": {"en": "Remote UI – Activity state correction", "de": "Remote UI – Aktivitätsstatus korrigieren"},
    "version": args.version,
    "description": {"en": "Activity tile state correction; no device commands.", "de": "Aktivitätsstatus im Kontextmenü korrigieren; keine Gerätebefehle."},
    "developer": {"name": "Activity state test build", "url": "https://github.com/unfoldedcircle/remote-ui"},
    "release_date": datetime.datetime.now(datetime.timezone.utc).date().isoformat(),
    "requirements": {"firmware_version": "=2.14.0"},
}
args.out.mkdir(parents=True, exist_ok=True)
archive = args.out / f"UCR3-Activity-State-{args.version}-arm64.tar.gz"
data = json.dumps(release, ensure_ascii=False, indent=2).encode()
with tarfile.open(archive, "w:gz") as tar:
    info = tarfile.TarInfo("release.json")
    info.size = len(data)
    info.mode = 0o644
    tar.addfile(info, io.BytesIO(data))
    info = tarfile.TarInfo("bin/remote-ui")
    info.size = binary.stat().st_size
    info.mode = 0o755
    with binary.open("rb") as f:
        tar.addfile(info, f)
with tarfile.open(archive, "r:gz") as tar:
    assert tar.getnames() == ["release.json", "bin/remote-ui"]
    assert tar.getmember("bin/remote-ui").mode == 0o755
    assert json.load(tar.extractfile("release.json")) == release
    with tar.extractfile("bin/remote-ui") as f:
        assert f.read(64) == header
digest = hashlib.file_digest(archive.open("rb"), "sha256").hexdigest()
archive.with_name(archive.name + ".sha256").write_text(f"{digest}  {archive.name}\n")
print(archive)
