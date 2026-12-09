#include "vh/signed_manifest.hpp"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
int failures = 0;
const std::string* expected_message = nullptr;
void expect(bool condition, const char* label) {
    if (!condition) { std::cerr << "FAIL: " << label << '\n'; ++failures; }
}

bool accept_only_exact_test_manifest(
    const std::uint8_t* message, std::size_t size,
    const std::uint8_t* signature, const std::uint8_t* public_key) noexcept {
    static constexpr char prefix[] = "VH-MANIFEST/1\n";
    if (!message || !signature || !public_key || size < sizeof(prefix) - 1u)
        return false;
    for (std::size_t i = 0; i < sizeof(prefix) - 1u; ++i)
        if (message[i] != static_cast<std::uint8_t>(prefix[i])) return false;
    return signature[0] == 0x5au && public_key[0] == 0x2au;
}

bool reject_signature(const std::uint8_t*, std::size_t,
                      const std::uint8_t*, const std::uint8_t*) noexcept {
    return false;
}
}

int main() {
    using namespace vh;
    const std::string manifest =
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

    TrustedSigningKey key{};
    key.key_id = "vh-ci-test";
    key.public_key[0] = 0x2au;
    std::array<std::uint8_t, kEd25519SignatureBytes> signature{};
    signature[0] = 0x5au;

    expected_message = &manifest;
    const auto good = verify_and_parse_signed_manifest(
        manifest, key.key_id, signature, &key, 1u, accept_only_exact_test_manifest);
    expect(good.accepted && good.status == SignedManifestStatus::Verified,
           "verify exact bytes then parse manifest");
    expect(good.accepted && good.manifest.id == "sample_diag",
           "return parsed fields after signature acceptance");

    const auto bad_signature = verify_and_parse_signed_manifest(
        manifest, key.key_id, signature, &key, 1u, reject_signature);
    expect(!bad_signature.accepted &&
           bad_signature.status == SignedManifestStatus::SignatureRejected,
           "reject before parsing when signature fails");

    auto tampered = manifest;
    tampered.replace(tampered.find("version=1.2.0") + 8u, 1u, "9");
    const auto changed_bytes = verify_and_parse_signed_manifest(
        tampered, key.key_id, signature, &key, 1u, accept_only_exact_test_manifest);
    expect(!changed_bytes.accepted &&
           changed_bytes.status == SignedManifestStatus::SignatureRejected,
           "one-byte mutation is rejected by verifier");

    auto malformed = manifest;
    malformed.replace(malformed.find("version="), 7u, "versioX");
    expected_message = &malformed;
    const auto invalid = verify_and_parse_signed_manifest(
        malformed, key.key_id, signature, &key, 1u, accept_only_exact_test_manifest);
    expect(!invalid.accepted &&
           invalid.status == SignedManifestStatus::MalformedManifest,
           "validly signed but malformed syntax is rejected after verification");

    const std::string oversized(kMaxManifestBytes + 1u, 'x');
    const auto too_large = verify_and_parse_signed_manifest(
        oversized, key.key_id, signature, &key, 1u, accept_only_exact_test_manifest);
    expect(!too_large.accepted && too_large.status == SignedManifestStatus::TooLarge,
           "reject oversized input before cryptographic callback");

    const auto no_backend = verify_and_parse_signed_manifest(
        manifest, key.key_id, signature, &key, 1u, nullptr);
    expect(!no_backend.accepted &&
           no_backend.signature.status == SignatureStatus::MissingVerifier,
           "fail closed without crypto backend");

    const TrustedSigningKey duplicate[] = {key, key};
    const auto duplicate_keys = verify_and_parse_signed_manifest(
        manifest, key.key_id, signature, duplicate, 2u, accept_only_exact_test_manifest);
    expect(!duplicate_keys.accepted &&
           duplicate_keys.signature.status == SignatureStatus::InvalidInput,
           "reject duplicate trust key IDs");

    if (failures) return EXIT_FAILURE;
    std::cout << "All signed manifest integration tests passed\n";
    return EXIT_SUCCESS;
}
