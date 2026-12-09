#pragma once

#include "vh/firmware.hpp"
#include "vh/module_manifest.hpp"
#include "vh/signed_manifest.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vh {

enum class SignedModuleStatus {
    Verified,
    EmptyModule,
    ManifestRejected,
    MetadataRejected,
    DigestMismatch
};

struct SignedModuleResult {
    SignedModuleStatus status{SignedModuleStatus::ManifestRejected};
    SignedManifestResult signed_manifest{};
    ManifestDecision metadata{false, "metadata validation not attempted"};
    bool accepted{false};
};

// Validates caller-supplied module bytes against a cryptographically verified
// manifest, then applies firmware/ABI/review policy. It never reads storage or
// executes the supplied bytes.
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
    bool reviewed_by_local_policy) noexcept;

} // namespace vh
