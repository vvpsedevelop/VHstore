#!/usr/bin/env python3
from __future__ import annotations
import argparse, math, os, shutil, struct, zlib, zipfile
from datetime import datetime
from pathlib import Path
import xml.etree.ElementTree as ET
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "ULTRA_BLACK"
IMAGE0 = OUT / "Image0"
CONTENT_ID = "UP9000-CUSA00000_00-ULTRABLACK000001"
TITLE_ID = "CUSA00000"
PASSCODE = "0" * 32

def png(path: Path, width: int, height: int) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.new("RGBA", (width, height), (0, 0, 0, 255)).save(path, format="PNG", optimize=True)

def make_theme_icon(path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    image = Image.new("RGBA", (512, 512), (0, 0, 0, 255))
    draw = ImageDraw.Draw(image)
    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 48)
    except OSError:
        font = ImageFont.load_default()
    for label, y in (("ULTRA", 202), ("BLACK", 264)):
        box = draw.textbbox((0, 0), label, font=font)
        x = (512 - (box[2] - box[0])) // 2
        draw.text((x, y), label, font=font, fill=(255, 255, 255, 255))

def make_vag(path: Path, kind: str) -> None:
    # Mono 48 kHz PS-ADPCM, filter 0. Generates a very short, soft mechanical tick.
    rate = 48000
    duration = {"cursor": 0.032, "decide": 0.044, "cancel": 0.038}[kind]
    count = int(rate * duration)
    freq = {"cursor": 1750.0, "decide": 1320.0, "cancel": 980.0}[kind]
    amp = {"cursor": 0.18, "decide": 0.22, "cancel": 0.16}[kind]
    samples = []
    for i in range(count):
        t = i / rate
        envelope = math.exp(-t * (95 if kind == "cursor" else 72))
        click = math.sin(2 * math.pi * freq * t) + 0.28 * math.sin(2 * math.pi * freq * 2.31 * t)
        samples.append(int(max(-32768, min(32767, click * envelope * amp * 32767))))
    while len(samples) % 28:
        samples.append(0)
    frames = bytearray()
    for start in range(0, len(samples), 28):
        block = samples[start:start+28]
        # Filter 0, shift 8: bounded 4-bit residuals with local feedback.
        nibbles = []
        prev = 0
        for sample in block:
            residual = sample - prev
            q = int(round(residual / 256))
            q = max(-8, min(7, q))
            recon = max(-32768, min(32767, prev + (q << 8)))
            nibbles.append(q & 0x0f)
            prev = recon
        packed = bytearray()
        for i in range(0, 28, 2):
            packed.append(nibbles[i] | (nibbles[i+1] << 4))
        frames += bytes((0x08, 0x00)) + packed
    name = ("ULTRABLACK_" + kind.upper()).encode("ascii")[:16].ljust(16, b"\0")
    header = b"VAGp" + struct.pack(">IIII", 0x20, 0, len(frames), rate) + (b"\0" * 12) + name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + frames)

def sfo(entries: dict[str, tuple[int, object, int]]) -> bytes:
    keys, data, index = bytearray(), bytearray(), []
    for key, (fmt, value, max_len) in sorted(entries.items()):
        key_offset = len(keys)
        keys += key.encode("utf-8") + b"\0"
        if fmt == 0x0404:
            raw = struct.pack("<I", int(value))
            used = 4
        else:
            encoded = str(value).encode("utf-8")
            raw = encoded[:max_len-1].ljust(max_len-1, b"\0") + b"\0"
            used = min(len(encoded) + 1, max_len)
        data_offset = len(data)
        index.append((key_offset, fmt, used, max(max_len, len(raw)), data_offset))
        data += raw
        while len(data) % 4:
            data += b"\0"
    key_start = 0x14 + len(index) * 0x10
    data_start = (key_start + len(keys) + 3) & ~3
    result = bytearray(struct.pack("<4sIIII", b"\0PSF", 0x00000101, key_start, data_start, len(index)))
    for row in index:
        result += struct.pack("<HHIII", *row)
    result += keys
    result += b"\0" * (data_start - len(result))
    result += data
    return bytes(result)

def build_gp4(image0: Path, destination: Path) -> None:
    root = ET.Element("psproject", {"fmt": "gp4", "version": "1000"})
    volume = ET.SubElement(root, "volume")
    ET.SubElement(volume, "volume_type").text = "pkg_ps4_theme"
    ET.SubElement(volume, "volume_id").text = "PS4VOLUME"
    ET.SubElement(volume, "volume_ts").text = datetime.utcnow().strftime("%Y-%m-%d %H:%M:%S")
    ET.SubElement(volume, "package", {
        "content_id": CONTENT_ID, "passcode": PASSCODE,
        "storage_type": "digital50", "app_type": "full",
        "version": "01.00", "app_version": "01.00",
    })
    chunks = ET.SubElement(volume, "chunk_info", {"chunk_count": "1", "scenario_count": "1"})
    chunk_list = ET.SubElement(chunks, "chunks")
    ET.SubElement(chunk_list, "chunk", {"id": "0", "layer_no": "0", "label": "Chunk #0"})
    scenarios = ET.SubElement(chunks, "scenarios", {"default_id": "0"})
    ET.SubElement(scenarios, "scenario", {
        "id": "0", "type": "sp", "initial_chunk_count": "1", "label": "Scenario #0"
    }).text = "0"
    files = ET.SubElement(root, "files", {"img_no": "0"})
    directory_tree: dict = {}
    for item in sorted(image0.rglob("*")):
        if item.is_file():
            rel = item.relative_to(image0).as_posix()
            ET.SubElement(files, "file", {
                "targ_path": rel, "orig_path": rel, "pfs_compression": "enable"
            })
            node = directory_tree
            for part in Path(rel).parts[:-1]:
                node = node.setdefault(part, {})
    def add_dirs(parent, children):
        for name, nested in children.items():
            child = ET.SubElement(parent, "dir", {"targ_name": name})
            add_dirs(child, nested)
    add_dirs(ET.SubElement(root, "rootdir"), directory_tree)
    ET.indent(root, space="  ")
    destination.write_bytes(
        b"\xef\xbb\xbf<?xml version=\"1.0\" encoding=\"utf-8\" standalone=\"yes\"?>\n"
        + ET.tostring(root, encoding="utf-8")
    )

def build() -> Path:
    if OUT.exists():
        shutil.rmtree(OUT)
    (IMAGE0 / "sce_sys").mkdir(parents=True)
    (IMAGE0 / "texture" / "background").mkdir(parents=True)
    (IMAGE0 / "sound").mkdir(parents=True)
    (IMAGE0 / "sce_sys" / "icon0.png").parent.mkdir(parents=True, exist_ok=True)
    png(IMAGE0 / "texture/background/homescreen.png", 1920, 1080)
    png(IMAGE0 / "texture/background/functionscreen.png", 1920, 1080)
    png(IMAGE0 / "texture/preview.png", 1920, 1080)
    make_theme_icon(IMAGE0 / "sce_sys/icon0.png")
    png(IMAGE0 / "sce_sys/pic1.png", 1920, 1080)
    shutil.copy2(ROOT / "theme/theme.xml", IMAGE0 / "theme.xml")
    for name in ("cursor", "decide", "cancel"):
        make_vag(IMAGE0 / "sound" / f"se_{name}.vag", name)
    provider = "VH Studio"
    entries = {
        "ATTRIBUTE": (0x0404, 0, 4),
        "CATEGORY": (0x0204, "ac", 4),
        "CONTENT_ID": (0x0204, CONTENT_ID, 48),
        "CONTENT_VER": (0x0204, "01.00", 8),
        "FORMAT": (0x0204, "obs", 4),
        "IRO_TAG": (0x0404, 2, 4),
        "PROVIDER": (0x0204, provider, 128),
        "PROVIDER_00": (0x0204, provider, 128),
        "TITLE": (0x0204, "ULTRA BLACK", 128),
        "TITLE_00": (0x0204, "ULTRA BLACK", 128),
        "TITLE_ID": (0x0204, TITLE_ID, 12),
        "VERSION": (0x0204, "01.00", 8),
        "PUBTOOLINFO": (0x0204, "c_date=" + datetime.utcnow().strftime("%Y%m%d"), 512),
    }
    (IMAGE0 / "sce_sys/param.sfo").write_bytes(sfo(entries))
    gp4 = OUT / "ULTRA_BLACK.gp4"
    build_gp4(IMAGE0, gp4)
    archive = OUT / "ULTRA_BLACK_SOURCE.zip"
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for item in sorted(OUT.rglob("*")):
            if item.is_file() and item != archive:
                zf.write(item, item.relative_to(OUT).as_posix())
    return OUT

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path, default=None)
    args = parser.parse_args()
    result = build()
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(result / "ULTRA_BLACK_SOURCE.zip", args.output)
    print(f"Theme source built: {result}")
    print(f"GP4 project: {result / 'ULTRA_BLACK.gp4'}")
    print(f"Source archive: {result / 'ULTRA_BLACK_SOURCE.zip'}")
