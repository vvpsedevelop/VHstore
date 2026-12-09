#include "vh/signed_module.hpp"

#include "vh/sha256.hpp"

namespace vh {

SignedModuleResult verify_signed_module_bytes(
    std::string_view manifest_bytes,
    std::string_view module_bytes,
    std::string_view key_id,
    const std::array<std::uint8_t, kEd25519SignatureBytes>& signature,
    const TrustedSigningKey* trusted_keys,
    std::size_t trusted_key_count,
    Ed25519VerifyCallback verifier,
    const FirmwareVersion& firmware,
    std::uint32_t host_abi_major,
    std::uint32_t host_abi_minor,
    bool reviewed_by_local_policy) noexcept {
    SignedModuleResult result{};
    if (module_bytes.empty()) {
        result.status = SignedModuleStatus::EmptyModule;
        return result;
    }

    result.signed_manifest = verify_and_parse_signed_manifest(
        manifest_bytes, key_id, signature, trusted_keys, trusted_key_count, verifier);
    if (!result.signed_manifest.accepted) {
        result.status = SignedModuleStatus::ManifestRejected;
        return result;
    }

    const auto& parsed = result.signed_manifest.manifest;
    const ModuleManifest metadata{
        parsed.id,
        parsed.version,
        parsed.firmware_min,
        parsed.firmware_max,
        parsed.sha256,
        parsed.abi_major,
        parsed.abi_minor,
        parsed.capabilities,
        true,
        reviewed_by_local_policy,
        parsed.auto_start
    };
    result.metadata = validate_module_manifest(
        metadata, firmware, host_abi_major, host_abi_minor);
    if (!result.metadata.accepted) {
        result.status = SignedModuleStatus::MetadataRejected;
        return result;
    }

    const auto actual_digest = sha256_hex(module_bytes);
    if (!sha256_matches_hex(actual_digest, parsed.sha256)) {
        result.status = SignedModuleStatus::DigestMismatch;
        return result;
    }

    result.status = SignedModuleStatus::Verified;
    result.accepted = true;
    return result;
}

} // namespace vh
