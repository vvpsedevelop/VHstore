#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vh {

inline constexpr std::size_t kEd25519PublicKeyBytes = 32u;
inline constexpr std::size_t kEd25519SignatureBytes = 64u;

struct TrustedSigningKey {
    std::string_view key_id;
    std::array<std::uint8_t, kEd25519PublicKeyBytes> public_key;
    bool revoked{false};
    bool enabled{true};
};

using Ed25519VerifyCallback = bool (*)(
    const std::uint8_t* message, std::size_t message_size,
    const std::uint8_t* signature, const std::uint8_t* public_key) noexcept;

enum class SignatureStatus {
    Verified,
    UnknownKey,
    KeyRevoked,
    KeyDisabled,
    InvalidInput,
    MissingVerifier,
    InvalidSignature
};

struct SignatureDecision {
    SignatureStatus status;
    std::string_view reason;
    bool accepted;
};

SignatureDecision verify_detached_manifest_signature(
    std::string_view key_id,
    const std::uint8_t* manifest_bytes,
    std::size_t manifest_size,
    const std::array<std::uint8_t, kEd25519SignatureBytes>& signature,
    const TrustedSigningKey* trusted_keys,
    std::size_t trusted_key_count,
    Ed25519VerifyCallback verifier) noexcept;

#if defined(VH_HAS_OPENSSL_ED25519)
bool ed25519_verify_openssl(
    const std::uint8_t* message, std::size_t message_size,
    const std::uint8_t* signature, const std::uint8_t* public_key) noexcept;
#endif

} // namespace vh
