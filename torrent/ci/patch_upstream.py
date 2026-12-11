#!/usr/bin/env python3
"""Apply the VHstore security patch to the pinned upstream PS4 Torrent source."""
from pathlib import Path

p = Path("src/metainfo.cpp")
s = p.read_text(encoding="utf-8")

anchor = "namespace {\n"
helper = r'''namespace {

static void require_safe_path_component(const std::string& value) {
    if (value.empty() || value == "." || value == "..") {
        throw std::runtime_error("metainfo: unsafe path component");
    }
    for (unsigned char c : value) {
        if (c < 0x20 || c == 0x7f || c == '/' || c == '\\\\' || c == ':') {
            throw std::runtime_error("metainfo: unsafe path component");
        }
    }
}
'''
if "require_safe_path_component" not in s:
    if anchor not in s:
        raise SystemExit("patch failed: anonymous namespace anchor missing")
    s = s.replace(anchor, helper, 1)

old = '''            if (!comp.is_string())
                throw std::runtime_error("metainfo: path component is not a string");
            f.path.push_back(comp.as_string());'''
new = '''            if (!comp.is_string())
                throw std::runtime_error("metainfo: path component is not a string");
            require_safe_path_component(comp.as_string());
            f.path.push_back(comp.as_string());'''
if old in s:
    s = s.replace(old, new, 1)
elif new not in s:
    raise SystemExit("patch failed: file path parser pattern not found")

old = '''    m.name         = require_string(info, "name");
    m.piece_length = require_int(info, "piece length");'''
new = '''    m.name         = require_string(info, "name");
    require_safe_path_component(m.name);
    m.piece_length = require_int(info, "piece length");'''
if old in s:
    s = s.replace(old, new, 1)
elif new not in s:
    raise SystemExit("patch failed: torrent name pattern not found")

p.write_text(s, encoding="utf-8")
print("Applied path-component validation to torrent name and every multi-file path.")
