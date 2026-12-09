#include "vh/signed_module.hpp"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
int failures = 0;
const std::string* expected_message = nullptr;
const std::string* expected_module = nullptr;

void expect(bool condition, const char* label) {
    if (!condition) { std::cerr << "FAIL: " << label << '\n'; ++failures; }
}

bool accept_exact_test_inputs(const std::uint8_t* message, std::size_t size,
                              const std::uint8_t* signature,
                              const std::uint8_t* public_key) noexcept {
    if (!message || !signature || !public_key || !expected_message ||
        size != expected_message->size()) return false;
    for (std::size_t i = 0; i < size; ++i)
        if (message[i] != static_cast<std::uint8_t>((*expected_message)[i])) return false;
    return signature[0] == 0x5au && public_key[0] == 0x2au;
}
}

int main() {
    using namespace vh;
    const std::string module = "VH test module bytes; not executable";
    const std::string manifest =
        "VH-MANIFEST/1\n"
        "id=sample_diag\n"
        "version=1.2.0\n"
        "firmware_min=14.00\n"
        "firmware_max=14.02\n"
        "sha256=" + sha256_hex(module) + "\n"
        "abi_major=1\n"
        "abi_minor=0\n"
        "capabilities=1\n"
        "auto_start=0\n";

    TrustedSigningKey key{};
    key.key_id = "vh-test-key";
    key.public_key[0] = 0x2au;
    std::array<std::uint8_t, kEd25519SignatureBytes> signature{};
    signature[0] = 0x5au;
    expected_message = &manifest;
    expected_module = &module;

    const auto good = verify_signed_module_bytes(
        manifest, module, key.key_id, signature, &key, 1u,
        accept_exact_test_inputs, FirmwareVersion{14, 2}, 1u, 0u, true);
    expect(good.accepted && good.status == SignedModuleStatus::Verified,
           "verify signature, metadata, firmware, ABI, and module digest");

    const auto unreviewed = verify_signed_module_bytes(
        manifest, module, key.key_id, signature, &key, 1u,
        accept_exact_test_inputs, FirmwareVersion{14, 2}, 1u, 0u, false);
    expect(!unreviewed.accepted &&
           unreviewed.status == SignedModuleStatus::MetadataRejected,
           "local review policy remains mandatory");

    const auto wrong_firmware = verify_signed_module_bytes(
        manifest, module, key.key_id, signature, &key, 1u,
        accept_exact_test_inputs, FirmwareVersion{14, 3}, 1u, 0u, true);
    expect(!wrong_firmware.accepted &&
           wrong_firmware.status == SignedModuleStatus::MetadataRejected,
           "firmware outside signed range is rejected");

    const auto wrong_abi = verify_signed_module_bytes(
        manifest, module, key.key_id, signature, &key, 1u,
        accept_exact_test_inputs, FirmwareVersion{14, 2}, 2u, 0u, true);
    expect(!wrong_abi.accepted &&
           wrong_abi.status == SignedModuleStatus::MetadataRejected,
           "incompatible ABI is rejected");

    const std::string substituted = module + " altered";
    const auto digest_mismatch = verify_signed_module_bytes(
        manifest, substituted, key.key_id, signature, &key, 1u,
        accept_exact_test_inputs, FirmwareVersion{14, 2}, 1u, 0u, true);
    expect(!digest_mismatch.accepted &&
           digest_mismatch.status == SignedModuleStatus::DigestMismatch,
           "module byte substitution is rejected by SHA-256");

    const auto empty = verify_signed_module_bytes(
        manifest, "", key.key_id, signature, &key, 1u,
        accept_exact_test_inputs, FirmwareVersion{14, 2}, 1u, 0u, true);
    expect(!empty.accepted && empty.status == SignedModuleStatus::EmptyModule,
           "empty module bytes rejected");

    if (failures) return EXIT_FAILURE;
    std::cout << "All signed module verification tests passed\n";
    return EXIT_SUCCESS;
}
