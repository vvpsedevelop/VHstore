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
};

// The callback must perform real Ed25519 verification over the exact message
// bytes supplied. This project intentionally ships no cryptographic backend.
using Ed25519VerifyCallback = bool (*)(
    const std::uint8_t* message, std::size_t message_size,
    const std::uint8_t* signature, const std::uint8_t* public_key) noexcept;

enum class SignatureStatus {
    Verified,
    UnknownKey,
    InvalidInput,
    MissingVerifier,
    InvalidSignature
};

struct SignatureDecision {
    SignatureStatus status;
    std::string_view reason;
    bool accepted;
};

// Verifies the exact manifest byte sequence; no parsing, normalization,
// canonicalization, file access, or module execution is performed here.
// Trust is established only by a key present in the caller-supplied allowlist.
// A null callback or any failed check is rejected.
SignatureDecision verify_detached_manifest_signature(
    std::string_view key_id,
    const std::uint8_t* manifest_bytes,
    std::size_t manifest_size,
    const std::array<std::uint8_t, kEd25519SignatureBytes>& signature,
    const TrustedSigningKey* trusted_keys,
    std::size_t trusted_key_count,
    Ed25519VerifyCallback verifier) noexcept;

} // namespace vh
