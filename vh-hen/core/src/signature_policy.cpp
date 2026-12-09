#include "vh/signature_policy.hpp"

namespace vh {
namespace {

bool valid_key_id(std::string_view value) noexcept {
    if (value.empty() || value.size() > 64u) return false;
    for (const char ch : value) {
        const bool valid = (ch >= 'a' && ch <= 'z') ||
                           (ch >= 'A' && ch <= 'Z') ||
                           (ch >= '0' && ch <= '9') ||
                           ch == '-' || ch == '_';
        if (!valid) return false;
    }
    return true;
}

} // namespace

SignatureDecision verify_detached_manifest_signature(
    std::string_view key_id,
    const std::uint8_t* manifest_bytes,
    std::size_t manifest_size,
    const std::array<std::uint8_t, kEd25519SignatureBytes>& signature,
    const TrustedSigningKey* trusted_keys,
    std::size_t trusted_key_count,
    Ed25519VerifyCallback verifier) noexcept {
    if (!valid_key_id(key_id) || manifest_bytes == nullptr || manifest_size == 0u ||
        trusted_keys == nullptr || trusted_key_count == 0u) {
        return {SignatureStatus::InvalidInput, "invalid signature-verification input", false};
    }
    const TrustedSigningKey* selected = nullptr;
    for (std::size_t i = 0u; i < trusted_key_count; ++i) {
        if (trusted_keys[i].key_id == key_id) {
            if (selected != nullptr) {
                return {SignatureStatus::InvalidInput, "duplicate trusted key identifier", false};
            }
            selected = &trusted_keys[i];
        }
    }
    if (selected == nullptr) {
        return {SignatureStatus::UnknownKey, "signing key is not in the trusted allowlist", false};
    }
    if (selected->revoked) {
        return {SignatureStatus::KeyRevoked, "signing key has been revoked", false};
    }
    if (!selected->enabled) {
        return {SignatureStatus::KeyDisabled, "signing key is disabled", false};
    }
    if (verifier == nullptr) {
        return {SignatureStatus::MissingVerifier, "no cryptographic verifier is configured", false};
    }

    if (!verifier(manifest_bytes, manifest_size, signature.data(),
                  selected->public_key.data())) {
        return {SignatureStatus::InvalidSignature, "detached signature verification failed", false};
    }

    return {SignatureStatus::Verified,
            "signature accepted by the configured verifier; module execution is not authorized",
            true};
}

} // namespace vh
