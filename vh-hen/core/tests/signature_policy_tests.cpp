#include "vh/signature_policy.hpp"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
int failures = 0;
void expect(bool condition, std::string_view name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
}

bool fake_accept(const std::uint8_t* message, std::size_t size,
                 const std::uint8_t* signature,
                 const std::uint8_t* public_key) noexcept {
    return message != nullptr && size == 4u && message[0] == 't' &&
           signature != nullptr && signature[0] == 0x5au &&
           public_key != nullptr && public_key[0] == 0x2au;
}

bool fake_reject(const std::uint8_t*, std::size_t,
                 const std::uint8_t*, const std::uint8_t*) noexcept {
    return false;
}
}

int main() {
    using namespace vh;
    const TrustedSigningKey keys[] = {{
        "vh-test-key",
        [] {
            std::array<std::uint8_t, kEd25519PublicKeyBytes> value{};
            value[0] = 0x2au;
            return value;
        }()
    }};
    const std::uint8_t message[] = {'t', 'e', 's', 't'};
    std::array<std::uint8_t, kEd25519SignatureBytes> signature{};
    signature[0] = 0x5au;

    const auto accepted = verify_detached_manifest_signature(
        "vh-test-key", message, sizeof(message), signature, keys, 1u, fake_accept);
    expect(accepted.accepted && accepted.status == SignatureStatus::Verified,
           "configured verifier acceptance is propagated");

    const auto no_backend = verify_detached_manifest_signature(
        "vh-test-key", message, sizeof(message), signature, keys, 1u, nullptr);
    expect(!no_backend.accepted && no_backend.status == SignatureStatus::MissingVerifier,
           "missing cryptographic backend fails closed");

    const auto unknown = verify_detached_manifest_signature(
        "attacker-key", message, sizeof(message), signature, keys, 1u, fake_accept);
    expect(!unknown.accepted && unknown.status == SignatureStatus::UnknownKey,
           "unknown signing key rejected");

    auto revoked_key = keys[0];
    revoked_key.revoked = true;
    const auto revoked = verify_detached_manifest_signature(
        "vh-test-key", message, sizeof(message), signature,
        &revoked_key, 1u, fake_accept);
    expect(!revoked.accepted && revoked.status == SignatureStatus::KeyRevoked,
           "revoked signing key rejected before verifier call");

    auto disabled_key = keys[0];
    disabled_key.enabled = false;
    const auto disabled = verify_detached_manifest_signature(
        "vh-test-key", message, sizeof(message), signature,
        &disabled_key, 1u, fake_accept);
    expect(!disabled.accepted && disabled.status == SignatureStatus::KeyDisabled,
           "disabled signing key rejected before verifier call");

    const auto invalid_signature = verify_detached_manifest_signature(
        "vh-test-key", message, sizeof(message), signature, keys, 1u, fake_reject);
    expect(!invalid_signature.accepted &&
           invalid_signature.status == SignatureStatus::InvalidSignature,
           "failed signature callback rejected");

    const auto null_message = verify_detached_manifest_signature(
        "vh-test-key", nullptr, sizeof(message), signature, keys, 1u, fake_accept);
    expect(!null_message.accepted && null_message.status == SignatureStatus::InvalidInput,
           "null message rejected");

    const auto empty_message = verify_detached_manifest_signature(
        "vh-test-key", message, 0u, signature, keys, 1u, fake_accept);
    expect(!empty_message.accepted && empty_message.status == SignatureStatus::InvalidInput,
           "empty message rejected");

    const auto malformed_id = verify_detached_manifest_signature(
        "../key", message, sizeof(message), signature, keys, 1u, fake_accept);
    expect(!malformed_id.accepted && malformed_id.status == SignatureStatus::InvalidInput,
           "malformed key identifier rejected");

    const TrustedSigningKey duplicate_keys[] = {keys[0], keys[0]};
    const auto duplicate = verify_detached_manifest_signature(
        "vh-test-key", message, sizeof(message), signature,
        duplicate_keys, 2u, fake_accept);
    expect(!duplicate.accepted && duplicate.status == SignatureStatus::InvalidInput,
           "duplicate trusted key identifier rejected");

    const auto no_keys = verify_detached_manifest_signature(
        "vh-test-key", message, sizeof(message), signature, nullptr, 0u, fake_accept);
    expect(!no_keys.accepted && no_keys.status == SignatureStatus::InvalidInput,
           "missing trusted allowlist rejected");

    if (failures != 0) {
        std::cerr << failures << " signature policy test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All signature policy tests passed (fake verifier; no crypto validation)\n";
    return EXIT_SUCCESS;
}
