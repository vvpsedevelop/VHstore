from pathlib import Path
import struct, xml.etree.ElementTree as ET, zlib

root = Path("build/ULTRA_BLACK/Image0")
required = [
    "sce_sys/param.sfo", "sce_sys/icon0.png", "sce_sys/pic1.png",
    "texture/background/homescreen.png", "texture/background/functionscreen.png",
    "texture/preview.png", "sound/se_cursor.vag", "sound/se_decide.vag", "sound/se_cancel.vag",
    "theme.xml",
]
for name in required:
    p = root / name
    assert p.is_file() and p.stat().st_size > 0, f"Missing: {name}"
sfo = (root / "sce_sys/param.sfo").read_bytes()
assert sfo[:4] == b"\0PSF", "Invalid PARAM.SFO header"
xml = ET.parse(root / "theme.xml").getroot()
assert xml.findtext("fontcolor") == "#FFFFFFFF"
assert xml.findtext("focuscolor") == "#FFFFFFFF"
assert xml.findtext("homescreen-dimmer") == "#00000000"
assert xml.findtext("functionscreen-dimmer") == "#00000000"
for name in required:
    if name.endswith(".vag"):
        data = (root / name).read_bytes()
        assert data[:4] == b"VAGp" and len(data) > 48, f"Invalid VAG: {name}"
for name, dims in [
    ("texture/background/homescreen.png", (1920,1080)),
    ("texture/background/functionscreen.png", (1920,1080)),
    ("texture/preview.png", (740,416)),
    ("sce_sys/icon0.png", (512,512)),
    ("sce_sys/pic1.png", (1920,1080)),
]:
    data = (root / name).read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    w,h = struct.unpack(">II", data[16:24])
    assert (w,h) == dims, f"Wrong dimensions: {name} {(w,h)}"
print("ULTRA BLACK validation passed")
