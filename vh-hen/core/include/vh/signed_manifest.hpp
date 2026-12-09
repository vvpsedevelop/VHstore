#pragma once

#include "vh/manifest_parser.hpp"
#include "vh/signature_policy.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vh {

enum class SignedManifestStatus {
    Verified,
    TooLarge,
    SignatureRejected,
    MalformedManifest
};

struct SignedManifestResult {
    SignedManifestStatus status{SignedManifestStatus::SignatureRejected};
    SignatureDecision signature{
        SignatureStatus::InvalidInput, "verification not attempted", false};
    ParsedModuleManifest manifest{};
    ManifestParseError parse_error{ManifestParseError::None};
    bool accepted{false};
};

// Verifies the detached signature over the exact supplied bytes first, then
// parses those same bytes. The returned string_views borrow manifest_bytes.
SignedManifestResult verify_and_parse_signed_manifest(
    std::string_view manifest_bytes,
    std::string_view key_id,
    const std::array<std::uint8_t, kEd25519SignatureBytes>& signature,
    const TrustedSigningKey* trusted_keys,
    std::size_t trusted_key_count,
    Ed25519VerifyCallback verifier) noexcept;

} // namespace vh
