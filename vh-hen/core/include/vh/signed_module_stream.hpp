#pragma once

#include "vh/firmware.hpp"
#include "vh/module_manifest.hpp"
#include "vh/signature_policy.hpp"
#include "vh/stream_hash.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vh {

enum class SignedModuleStreamStatus {
    Verified,
    ManifestRejected,
    MetadataRejected,
    EmptyModule,
    StreamRejected,
    DigestMismatch
};

struct SignedModuleStreamResult {
    SignedModuleStreamStatus status{SignedModuleStreamStatus::ManifestRejected};
    SignatureDecision signature{
        SignatureStatus::InvalidInput, "verification not attempted", false};
    ManifestDecision metadata{false, "metadata validation not attempted"};
    StreamHashResult stream{};
    bool accepted{false};
};

// Verifies signed manifest metadata, then hashes caller-provided module stream
// with sha256_stream's bounded 4 KiB buffer and hard byte limit. No paths,
// filesystem access, installation, mapping, or execution are performed.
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
    std::size_t chunk_size = 4096u);

} // namespace vh
