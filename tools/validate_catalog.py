#!/usr/bin/env python3
"""Validate VHstore's catalog manifest using only the Python standard library."""
import json
import re
import sys
from pathlib import Path
from urllib.parse import urlparse

CATALOG = Path(__file__).resolve().parents[1] / "catalog" / "catalog.json"
REQUIRED = ("id", "title", "description", "category", "sourceUrl", "license")
SAFE_DOWNLOAD_MODES = {"official-release-page"}
BLOCKED_HOSTS = {"ps4torrent.net", "gametorrent.org", "love-games1.net"}
SHA256 = re.compile(r"^[0-9a-f]{64}$")


def fail(message: str) -> None:
    print(f"CATALOG ERROR: {message}", file=sys.stderr)
    raise SystemExit(1)


def main() -> None:
    try:
        data = json.loads(CATALOG.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot read valid JSON: {exc}")

    if data.get("schemaVersion") != 1:
        fail("schemaVersion must be 1")
    items = data.get("items")
    if not isinstance(items, list) or not items:
        fail("items must be a non-empty array")

    seen = set()
    for index, item in enumerate(items):
        where = f"items[{index}]"
        if not isinstance(item, dict):
            fail(f"{where} must be an object")
        for field in REQUIRED:
            if not isinstance(item.get(field), str) or not item[field].strip():
                fail(f"{where}.{field} is required")
        item_id = item["id"]
        if item_id in seen:
            fail(f"duplicate id: {item_id}")
        seen.add(item_id)

        parsed = urlparse(item["sourceUrl"])
        if parsed.scheme != "https" or not parsed.netloc:
            fail(f"{where}.sourceUrl must be an HTTPS URL")
        host = parsed.hostname.lower().removeprefix("www.") if parsed.hostname else ""
        if host in BLOCKED_HOSTS or parsed.scheme in {"magnet", "torrent"}:
            fail(f"{where}.sourceUrl points to a third-party torrent source; use the developer release page")
        forbidden_fields = {"torrentUrl", "magnetUrl", "debridUrl", "pkgUrl", "directDownloadUrl"}
        if forbidden_fields.intersection(item):
            fail(f"{where} contains a direct/torrent download field; VHstore stores authorized release-page links only")
        mode = item.get("downloadMode")
        if mode not in SAFE_DOWNLOAD_MODES:
            fail(f"{where}.downloadMode must be official-release-page")
        if item.get("redistribution", "link-only-to-developer-release") != "link-only-to-developer-release":
            fail(f"{where}: binaries must be linked from an authorized release page")
        digest = item.get("sha256")
        if digest is not None and not SHA256.fullmatch(digest):
            fail(f"{where}.sha256 must be 64 lowercase hexadecimal characters")
        size = item.get("sizeBytes")
        if size is not None and (not isinstance(size, int) or size <= 0):
            fail(f"{where}.sizeBytes must be a positive integer")
        if item.get("artworkUrl"):
            art = urlparse(item["artworkUrl"])
            if art.scheme != "https" or not art.netloc:
                fail(f"{where}.artworkUrl must be HTTPS")

    print(f"Catalog OK: {len(items)} entries, {len(seen)} unique IDs")


if __name__ == "__main__":
    main()
