#include "vh/manifest_parser.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
int failures = 0;
void expect(bool value, const char* label) {
    if (!value) { std::cerr << "FAIL: " << label << '\n'; ++failures; }
}
}

int main() {
    const std::string valid =
        "VH-MANIFEST/1\n"
        "id=sample_diag\n"
        "version=1.2.0\n"
        "firmware_min=14.00\n"
        "firmware_max=14.02\n"
        "sha256=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n"
        "abi_major=1\n"
        "abi_minor=0\n"
        "capabilities=1\n"
        "auto_start=0\n";
    const auto parsed = vh::parse_module_manifest(valid);
    expect(parsed.ok, "accept valid fixed-order manifest");
    expect(parsed.ok && parsed.manifest.id == "sample_diag", "preserve identifier view");
    expect(parsed.ok && parsed.manifest.abi_major == 1u, "parse ABI major");
    expect(parsed.ok && parsed.manifest.capabilities == 1u, "parse capabilities");
    expect(parsed.ok && !parsed.manifest.auto_start, "parse disabled auto-start");

    expect(vh::parse_module_manifest("").error == vh::ManifestParseError::EmptyInput,
           "reject empty input");
    expect(vh::parse_module_manifest(valid + "extra=x\n").error ==
           vh::ManifestParseError::UnexpectedField, "reject trailing extra field");
    expect(vh::parse_module_manifest(valid.substr(0, valid.size() - 1u)).error ==
           vh::ManifestParseError::InvalidLineEnding, "require final LF");
    auto changed = valid;
    changed.replace(0, 13, "VH-MANIFEST/2");
    expect(!vh::parse_module_manifest(changed).ok, "reject unsupported format version");
    changed = valid;
    const auto id = changed.find("id=sample_diag");
    changed.replace(id, 2, "x=");
    expect(!vh::parse_module_manifest(changed).ok, "reject unknown field name");
    changed = valid;
    const auto ver = changed.find("version=1.2.0");
    changed.replace(ver, 7, "id");
    expect(!vh::parse_module_manifest(changed).ok, "reject duplicate or reordered key");
    changed = valid;
    changed.replace(changed.find("abi_major=1"), 11, "abi_major=01");
    expect(vh::parse_module_manifest(changed).error ==
           vh::ManifestParseError::InvalidNumber, "reject non-canonical leading zero");
    changed = valid;
    changed.replace(changed.find("abi_minor=0"), 11, "abi_minor=4294967296");
    expect(vh::parse_module_manifest(changed).error ==
           vh::ManifestParseError::InvalidNumber, "reject integer overflow");
    changed = valid;
    changed.replace(changed.find("auto_start=0"), 12, "auto_start=yes");
    expect(vh::parse_module_manifest(changed).error ==
           vh::ManifestParseError::InvalidNumber, "reject non-boolean auto-start");
    changed = valid;
    changed.replace(changed.find("version=1.2.0"), 12, "version=1.2.0\r");
    expect(vh::parse_module_manifest(changed).error ==
           vh::ManifestParseError::InvalidLineEnding, "reject CRLF and embedded CR");
    changed = valid;
    changed.insert(changed.find("version=") + 8u, 1u, static_cast<char>(0x7f));
    expect(vh::parse_module_manifest(changed).error ==
           vh::ManifestParseError::InvalidLineEnding, "reject non-ASCII bytes");
    changed = valid;
    changed.insert(changed.find("version=") + 8u, 1u, static_cast<char>(0x01));
    expect(vh::parse_module_manifest(changed).error ==
           vh::ManifestParseError::InvalidLineEnding, "reject control bytes");
    const std::string too_large(vh::kMaxManifestBytes + 1u, 'x');
    expect(vh::parse_module_manifest(too_large).error == vh::ManifestParseError::TooLarge,
           "enforce manifest byte limit");

    if (failures) return EXIT_FAILURE;
    std::cout << "All manifest parser tests passed\n";
    return EXIT_SUCCESS;
}
