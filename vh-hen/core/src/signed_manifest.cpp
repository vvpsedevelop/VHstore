#include "vh/signed_manifest.hpp"

namespace vh {

SignedManifestResult verify_and_parse_signed_manifest(
    std::string_view manifest_bytes,
    std::string_view key_id,
    const std::array<std::uint8_t, kEd25519SignatureBytes>& signature,
    const TrustedSigningKey* trusted_keys,
    std::size_t trusted_key_count,
    Ed25519VerifyCallback verifier) noexcept {
    SignedManifestResult result{};
    if (manifest_bytes.size() > kMaxManifestBytes) {
        result.status = SignedManifestStatus::TooLarge;
        result.parse_error = ManifestParseError::TooLarge;
        return result;
    }

    result.signature = verify_detached_manifest_signature(
        key_id,
        reinterpret_cast<const std::uint8_t*>(manifest_bytes.data()),
        manifest_bytes.size(),
        signature,
        trusted_keys,
        trusted_key_count,
        verifier);
    if (!result.signature.accepted) {
        result.status = SignedManifestStatus::SignatureRejected;
        return result;
    }

    const auto parsed = parse_module_manifest(manifest_bytes);
    if (!parsed.ok) {
        result.status = SignedManifestStatus::MalformedManifest;
        result.parse_error = parsed.error;
        return result;
    }

    result.status = SignedManifestStatus::Verified;
    result.manifest = parsed.manifest;
    result.accepted = true;
    return result;
}

} // namespace vh
