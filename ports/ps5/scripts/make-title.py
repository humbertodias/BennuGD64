import json
import pathlib
import shlex
import struct
import sys
import zlib
from zipfile import ZIP_DEFLATED, ZipFile

# make-title.py <title dir> <archive> <pkg.env> [title]
# An empty or missing title keeps pkg.env's.
directory, archive_path, metadata = sys.argv[1:4]
fields = {}
for field in shlex.split(pathlib.Path(metadata).read_text(encoding="utf-8"), comments=True):
    name, value = field.split("=", 1)
    fields[name] = value
if len(sys.argv) > 4 and sys.argv[4]:
    fields["TITLE"] = sys.argv[4]

title_id = fields["TITLE_ID"]
folder_id = fields["FOLDER_TITLE_ID"]
content_id = fields["CONTENT_ID"]
title = fields["TITLE"]
version = fields["VERSION"]
root = pathlib.Path(directory)
sce_sys = root / "sce_sys"
major, minor = map(int, version.split("."))
param = {
    "ageLevel": {"default": 0},
    "applicationCategoryType": 0,
    "applicationDrmType": "free",
    "attribute": 0,
    "conceptId": title_id[4:],
    "contentBadgeType": 1,
    "contentId": content_id,
    "contentVersion": f"{major:02d}.{minor:03d}.000",
    "downloadDataSize": 256,
    "gameIntent": {"permittedIntents": [{"intentType": "launchActivity"}]},
    "localizedParameters": {"defaultLanguage": "en-US", "en-US": {"titleName": title}},
    "masterVersion": version,
    "requiredSystemSoftwareVersion": "0x0000000000000000",
    "sdkVersion": "0x0000000000000000",
    "titleId": title_id,
}
(sce_sys / "param.json").write_text(json.dumps(param, indent=2) + "\n", encoding="utf-8")

def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)


width = height = 512
rows = []
for y in range(height):
    row = bytearray([0])
    for x in range(width):
        band = 18 if ((x // 64) + (y // 64)) % 2 else 0
        row.extend((20 + band, 36 + band, 96 + band))
    rows.append(bytes(row))
raw = b"".join(rows)
png = (
    b"\x89PNG\r\n\x1a\n"
    + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    + chunk(b"IDAT", zlib.compress(raw, 9))
    + chunk(b"IEND", b"")
)
(sce_sys / "icon0.png").write_bytes(png)

param.update(titleId=folder_id, conceptId=folder_id[4:],
             contentId=content_id.replace(title_id, folder_id, 1))
with ZipFile(archive_path, "w", compression=ZIP_DEFLATED) as archive:
    archive.writestr(f"{folder_id}/sce_sys/param.json", json.dumps(param, indent=2) + "\n")
    for filename in ("eboot.bin", "sce_sys/icon0.png", "sce_module/libc.prx",
                     "sce_module/libc.prx.LICENSE.txt", "data/main.dcb",
                     "key2joy.cfg", "data/key2joy.cfg"):
        # A native game has its program in eboot.bin and no main.dcb.
        if filename == "data/main.dcb" and not (root / filename).exists():
            continue
        archive.write(root / filename, f"{folder_id}/{filename}")
