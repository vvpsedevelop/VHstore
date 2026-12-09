#include "vh/signed_module_stream.hpp"

#include "vh/manifest_parser.hpp"
#include "vh/module_manifest.hpp"
#include "vh/signed_manifest.hpp"
#include "vh/sha256.hpp"

namespace vh {

SignedModuleStreamResult verify_signed_module_stream(
    std::string_view manifest_bytes,
    std::string_view key_id,
    const std::array<std::uint8_t, kEd25519SignatureBytes>& signature,
    const TrustedSigningKey* trusted_keys,
    std::size_t trusted_key_count,
    Ed25519VerifyCallback verifier,
    const FirmwareVersion& firmware,
    std::uint32_t host_abi_major,
    std::uint32_t host_abi_minor,
    bool reviewed_by_local_policy,
    StreamReadCallback reader,
    void* reader_context,
    std::uint64_t max_module_bytes,
    std::size_t chunk_size) {
    SignedModuleStreamResult result{};
    const auto signed_manifest = verify_and_parse_signed_manifest(
        manifest_bytes, key_id, signature, trusted_keys, trusted_key_count, verifier);
    result.signature = signed_manifest.signature;
    if (!signed_manifest.accepted) {
        result.status = SignedModuleStreamStatus::ManifestRejected;
        return result;
    }

    const auto& parsed = signed_manifest.manifest;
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
        result.status = SignedModuleStreamStatus::MetadataRejected;
        return result;
    }

    result.stream = sha256_stream(reader, reader_context, max_module_bytes, chunk_size);
    if (result.stream.status != StreamHashStatus::Ok) {
        result.status = SignedModuleStreamStatus::StreamRejected;
        return result;
    }
    if (result.stream.bytes_hashed == 0u) {
        result.status = SignedModuleStreamStatus::EmptyModule;
        return result;
    }
    if (!sha256_matches_hex(result.stream.sha256, parsed.sha256)) {
        result.status = SignedModuleStreamStatus::DigestMismatch;
        return result;
    }

    result.status = SignedModuleStreamStatus::Verified;
    result.accepted = true;
    return result;
}

} // namespace vh
