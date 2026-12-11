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
        if (c < 0x20 || c == 0x7f || c == '/' || c == '\\' || c == ':') {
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


# Bundle the mandatory OpenOrbis runtime PRXs. Without these, the PKG may install
# but PS4 reports "The data is corrupted" when the app is launched.
makefile = Path("Makefile")
mk = makefile.read_text(encoding="utf-8")
old_assets = """$(PKG_ROOT)/sce_sys/param.sfo: assets/param.sfo
\t@mkdir -p $(PKG_ROOT)/sce_sys/about
\t@cp $< $@
\t@cp assets/icon0.png $(PKG_ROOT)/sce_sys/icon0.png 2>/dev/null || true
\t@cp $(OOSDK)/src/modules/right.sprx $(PKG_ROOT)/sce_sys/about/right.sprx 2>/dev/null || true
"""
new_assets = """$(PKG_ROOT)/sce_sys/param.sfo: assets/param.sfo
\t@mkdir -p $(PKG_ROOT)/sce_sys/about $(PKG_ROOT)/sce_module
\t@cp $< $@
\t@cp assets/icon0.png $(PKG_ROOT)/sce_sys/icon0.png 2>/dev/null || true
\t@cp $(OOSDK)/samples/piglet/sce_sys/about/right.sprx $(PKG_ROOT)/sce_sys/about/right.sprx
\t@cp $(OOSDK)/samples/piglet/sce_module/libc.prx $(PKG_ROOT)/sce_module/libc.prx
\t@cp $(OOSDK)/samples/piglet/sce_module/libSceFios2.prx $(PKG_ROOT)/sce_module/libSceFios2.prx
"""
if old_assets in mk:
    mk = mk.replace(old_assets, new_assets, 1)
elif new_assets not in mk:
    raise SystemExit("patch failed: Makefile asset recipe not found")

line = """\t@echo '\t\t<file targ_path="sce_sys/param.sfo" orig_path="pkg_root/sce_sys/param.sfo" />' >> $@
"""
entries = line + """\t@echo '\t\t<file targ_path="sce_sys/about/right.sprx" orig_path="pkg_root/sce_sys/about/right.sprx" />' >> $@
\t@echo '\t\t<file targ_path="sce_module/libc.prx" orig_path="pkg_root/sce_module/libc.prx" />' >> $@
\t@echo '\t\t<file targ_path="sce_module/libSceFios2.prx" orig_path="pkg_root/sce_module/libSceFios2.prx" />' >> $@
"""
if entries not in mk:
    if line not in mk:
        raise SystemExit("patch failed: GP4 file list insertion point not found")
    mk = mk.replace(line, entries, 1)

old_conditional = """\t@if [ -f "$(PKG_ROOT)/sce_sys/about/right.sprx" ]; then \\
\t\techo '\t\t<file targ_path="sce_sys/about/right.sprx" orig_path="pkg_root/sce_sys/about/right.sprx" />' >> $@; \\
\tfi
"""
mk = mk.replace(old_conditional, "")

old_root = """\t@echo '\t\t<dir targ_name="about" />' >> $@
\t@echo '\t</dir>' >> $@
\t@echo '\t</rootdir>' >> $@
"""
new_root = """\t@echo '\t\t<dir targ_name="about" />' >> $@
\t@echo '\t</dir>' >> $@
\t@echo '\t<dir targ_name="sce_module" />' >> $@
\t@echo '\t</rootdir>' >> $@
"""
if old_root in mk:
    mk = mk.replace(old_root, new_root, 1)
elif new_root not in mk:
    raise SystemExit("patch failed: GP4 rootdir insertion point not found")

makefile.write_text(mk, encoding="utf-8")
print("Bundled required OpenOrbis runtime PRXs and updated GP4 package layout.")
