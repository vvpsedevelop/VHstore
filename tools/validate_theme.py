from pathlib import Path
import struct, xml.etree.ElementTree as ET
from PIL import Image

root = Path("build/VH_MODS_DARK/Image0")
required = [
    "sce_sys/param.sfo", "sce_sys/icon0.png", "sce_sys/pic1.png",
    "texture/background/homescreen.png", "texture/background/functionscreen.png",
    "texture/preview.png", "sound/se_cursor.vag", "sound/se_decide.vag",
    "sound/se_cancel.vag", "theme.xml",
]
for name in required:
    p = root / name
    assert p.is_file() and p.stat().st_size > 0, f"Missing: {name}"

xml = ET.parse(root / "theme.xml").getroot()
assert xml.findtext("themecolor") == "4"
assert xml.findtext("fontcolor") == "#FFFFFFFF"
assert xml.findtext("focuscolor") == "#FFFFFFFF"
for key in ("homescreen-dimmer", "functionscreen-dimmer", "titlename-dimmer"):
    assert xml.findtext(key) == "#00000000", f"{key} must be transparent"

def read_sfo(path: Path):
    data = path.read_bytes()
    assert data[:4] == b"\0PSF", "Invalid PARAM.SFO header"
    _, _, key_start, data_start, count = struct.unpack_from("<4sIIII", data, 0)
    result = {}
    for i in range(count):
        key_off, fmt, length, max_len, value_off = struct.unpack_from("<HHIII", data, 0x14 + i * 0x10)
        key_end = data.index(0, key_start + key_off)
        key = data[key_start + key_off:key_end].decode("utf-8")
        value = data[data_start + value_off:data_start + value_off + length]
        if fmt == 0x0404:
            result[key] = struct.unpack("<I", value[:4])[0]
        else:
            result[key] = value.rstrip(b"\0").decode("utf-8")
    return result

sfo = read_sfo(root / "sce_sys/param.sfo")
assert sfo.get("CATEGORY") == "ac"
assert sfo.get("IRO_TAG") == 2
assert sfo.get("CONTENT_ID") == "UP9000-CUSA00000_00-VHMODSDARK000001"
assert sfo.get("TITLE_ID") == "CUSA00000"

for name, dims in [
    ("texture/background/homescreen.png", (1920,1080)),
    ("texture/background/functionscreen.png", (1920,1080)),
    ("texture/preview.png", (1920,1080)),
    ("sce_sys/pic1.png", (1920,1080)),
    ("sce_sys/icon0.png", (512,512)),
]:
    with Image.open(root / name) as image:
        image.load()
        assert image.size == dims, f"Wrong dimensions: {name} {image.size}"
        if name != "sce_sys/icon0.png":
            assert image.mode in ("RGB", "RGBA"), f"Wrong image mode: {name}"
            assert image.getpixel((960, 540))[:3] == (5, 6, 8), f"Unexpected background center: {name}"
            assert len(image.getcolors(maxcolors=1000000) or []) > 20, f"RGB lighting missing: {name}"

icon = Image.open(root / "sce_sys/icon0.png").convert("RGBA")
assert any(r > 240 and g > 240 and b > 240 and a == 255 for r,g,b,a in icon.getdata())

for name in ("se_cursor.vag", "se_decide.vag", "se_cancel.vag"):
    data = (root / "sound" / name).read_bytes()
    assert data[:4] == b"VAGp", f"Invalid VAG header: {name}"
    version, size, rate = struct.unpack_from(">III", data, 4)
    assert version == 0x20
    assert rate == 48000
    assert size == len(data) - 48
    assert size > 0 and size % 16 == 0
    assert (data[48] & 0x0F) == 4, f"Unexpected ADPCM shift: {name}"
    assert data[-15] == 0x07, f"VAG final frame is not marked as end: {name}"

gp4 = ET.parse(Path("build/VH_MODS_DARK/VH_MODS_DARK.gp4")).getroot()
assert gp4.findtext("./volume/volume_type") == "pkg_ps4_theme"
assert gp4.find("./volume/package").get("content_id") == sfo["CONTENT_ID"]
assert gp4.find("./volume/package").get("passcode") == "0" * 32
assert gp4.find("./volume/package").get("storage_type") is None
assert gp4.find("./volume/package").get("app_type") is None
assert gp4.find("./volume/chunk_info") is None
for file_entry in gp4.findall("./files/file"):
    assert file_entry.get("orig_path") == file_entry.get("targ_path")

# The PKG header is signed after assembly; never patch fields in it afterward.
# IRO_TAG belongs in PARAM.SFO, while the GP4 volume selects pkg_ps4_theme.
pkg_path = Path("build/VH_MODS_DARK/VH_MODS_DARK.pkg")
if pkg_path.exists():
    import hashlib
    pkg = pkg_path.read_bytes()
    assert struct.unpack_from(">I", pkg, 0x74)[0] == 0x1B, "Theme PKG must use PS4AC content type"
    assert hashlib.sha256(pkg[:0xFE0]).digest() == pkg[0xFE0:0x1000], "PKG header digest was modified after signing"

assert len(gp4.findall("./files/file")) == len(list(root.rglob("*"))) - len([p for p in root.rglob("*") if p.is_dir()])
print("VH MODS DARK source validation passed")
