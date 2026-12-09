#include "vh/signature_policy.hpp"
#include "vh/signed_manifest.hpp"
#include "vh/signed_module.hpp"
#include "vh/signed_module_stream.hpp"
#include "vh/sha256.hpp"

#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

namespace {
int failures = 0;
void expect(bool condition, std::string_view name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
}

struct MemoryReader {
    std::string_view bytes;
    std::size_t offset{0u};
};

vh::StreamReadResult read_memory(void* opaque, std::uint8_t* buffer,
                                 std::size_t capacity, std::size_t* bytes_read) {
    auto& reader = *static_cast<MemoryReader*>(opaque);
    *bytes_read = 0u;
    if (reader.offset == reader.bytes.size()) return vh::StreamReadResult::EndOfStream;
    const auto count = std::min(capacity, reader.bytes.size() - reader.offset);
    for (std::size_t i = 0; i < count; ++i)
        buffer[i] = static_cast<std::uint8_t>(static_cast<unsigned char>(
            reader.bytes[reader.offset + i]));
    reader.offset += count;
    *bytes_read = count;
    return vh::StreamReadResult::Data;
}

}

int main() {
    using namespace vh;

    // Deterministic test-only seed. Never reuse test material for releases.
    std::array<std::uint8_t, 32u> private_seed{};
    for (std::size_t i = 0u; i < private_seed.size(); ++i) {
        private_seed[i] = static_cast<std::uint8_t>(i + 1u);
    }

    EVP_PKEY* private_key = EVP_PKEY_new_raw_private_key(
        EVP_PKEY_ED25519, nullptr, private_seed.data(), private_seed.size());
    if (private_key == nullptr) {
        std::cerr << "Could not create ephemeral Ed25519 test key\n";
        return EXIT_FAILURE;
    }

    std::array<std::uint8_t, kEd25519PublicKeyBytes> public_key{};
    std::size_t public_key_size = public_key.size();
    const bool public_key_ok =
        EVP_PKEY_get_raw_public_key(private_key, public_key.data(), &public_key_size) == 1 &&
        public_key_size == public_key.size();

    const std::uint8_t message[] = {
        'V','H',' ','m','a','n','i','f','e','s','t',' ','t','e','s','t'
    };
    std::array<std::uint8_t, kEd25519SignatureBytes> signature{};
    std::size_t signature_size = signature.size();
    EVP_MD_CTX* signing_context = EVP_MD_CTX_new();
    const bool signing_initialized = signing_context != nullptr &&
        EVP_DigestSignInit(signing_context, nullptr, nullptr, nullptr, private_key) == 1;
    const bool signed_ok = signing_initialized &&
        EVP_DigestSign(signing_context, signature.data(), &signature_size,
                       message, sizeof(message)) == 1 &&
        signature_size == signature.size();

    expect(public_key_ok, "derive raw Ed25519 public key");
    expect(signed_ok, "create deterministic test signature");

    if (public_key_ok && signed_ok) {
        const TrustedSigningKey trusted[] = {{"vh-ci-test", public_key}};
        const auto valid = verify_detached_manifest_signature(
            "vh-ci-test", message, sizeof(message), signature,
            trusted, 1u, ed25519_verify_openssl);
        expect(valid.accepted && valid.status == SignatureStatus::Verified,
               "real OpenSSL Ed25519 signature verifies");

        auto altered_message = std::array<std::uint8_t, sizeof(message)>{};
        for (std::size_t i = 0u; i < sizeof(message); ++i) {
            altered_message[i] = message[i];
        }
        altered_message[0] ^= 0x01u;
        const auto altered = verify_detached_manifest_signature(
            "vh-ci-test", altered_message.data(), altered_message.size(),
            signature, trusted, 1u, ed25519_verify_openssl);
        expect(!altered.accepted && altered.status == SignatureStatus::InvalidSignature,
               "one-byte manifest modification invalidates signature");

        auto altered_signature = signature;
        altered_signature[0] ^= 0x80u;
        const auto bad_signature = verify_detached_manifest_signature(
            "vh-ci-test", message, sizeof(message), altered_signature,
            trusted, 1u, ed25519_verify_openssl);
        expect(!bad_signature.accepted &&
               bad_signature.status == SignatureStatus::InvalidSignature,
               "modified signature is rejected");

        const std::string manifest =
            "VH-MANIFEST/1\n"
            "id=sample_diag\n"
            "version=1.2.0\n"
            "firmware_min=14.00\n"
            "firmware_max=14.02\n"
            "sha256=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n"
            "abi_major=1\n"
            "abi_minor=0\n"
            "capabilities=1\n"
            "auto_start=0\n";
        std::array<std::uint8_t, kEd25519SignatureBytes> manifest_signature{};
        std::size_t manifest_signature_size = manifest_signature.size();
        EVP_MD_CTX* manifest_sign_context = EVP_MD_CTX_new();
        const bool manifest_sign_initialized = manifest_sign_context != nullptr &&
            EVP_DigestSignInit(manifest_sign_context, nullptr, nullptr, nullptr,
                               private_key) == 1;
        const bool manifest_signed = manifest_sign_initialized &&
            EVP_DigestSign(manifest_sign_context, manifest_signature.data(),
                           &manifest_signature_size,
                           reinterpret_cast<const std::uint8_t*>(manifest.data()),
                           manifest.size()) == 1 &&
            manifest_signature_size == manifest_signature.size();
        expect(manifest_signed, "sign exact VH-MANIFEST/1 bytes");
        if (manifest_signed) {
            const auto parsed = verify_and_parse_signed_manifest(
                manifest, "vh-ci-test", manifest_signature, trusted, 1u,
                ed25519_verify_openssl);
            expect(parsed.accepted && parsed.manifest.id == "sample_diag",
                   "real Ed25519 verifies and parses signed manifest");

            auto modified = manifest;
            modified[modified.find("version=1.2.0") + 8u] = '9';
            const auto rejected = verify_and_parse_signed_manifest(
                modified, "vh-ci-test", manifest_signature, trusted, 1u,
                ed25519_verify_openssl);
            expect(!rejected.accepted &&
                   rejected.status == SignedManifestStatus::SignatureRejected,
                   "real Ed25519 rejects modified signed manifest bytes");
        }
        EVP_MD_CTX_free(manifest_sign_context);

        const std::string module_bytes = "VH host test module bytes";
        const std::string module_manifest =
            "VH-MANIFEST/1\n"
            "id=sample_diag\n"
            "version=1.2.0\n"
            "firmware_min=14.00\n"
            "firmware_max=14.02\n"
            "sha256=" + sha256_hex(module_bytes) + "\n"
            "abi_major=1\n"
            "abi_minor=0\n"
            "capabilities=1\n"
            "auto_start=0\n";
        std::array<std::uint8_t, kEd25519SignatureBytes> module_signature{};
        std::size_t module_signature_size = module_signature.size();
        EVP_MD_CTX* module_sign_context = EVP_MD_CTX_new();
        const bool module_sign_initialized = module_sign_context != nullptr &&
            EVP_DigestSignInit(module_sign_context, nullptr, nullptr, nullptr,
                               private_key) == 1;
        const bool module_signed = module_sign_initialized &&
            EVP_DigestSign(module_sign_context, module_signature.data(),
                           &module_signature_size,
                           reinterpret_cast<const std::uint8_t*>(module_manifest.data()),
                           module_manifest.size()) == 1 &&
            module_signature_size == module_signature.size();
        expect(module_signed, "sign manifest containing actual module digest");
        if (module_signed) {
            const auto verified_module = verify_signed_module_bytes(
                module_manifest, module_bytes, "vh-ci-test", module_signature,
                trusted, 1u, ed25519_verify_openssl, FirmwareVersion{14, 2},
                1u, 0u, true);
            expect(verified_module.accepted &&
                   verified_module.status == SignedModuleStatus::Verified,
                   "real Ed25519, module SHA-256, firmware and ABI validation pass");

            MemoryReader module_reader{module_bytes};
            const auto streamed_module = verify_signed_module_stream(
                module_manifest, "vh-ci-test", module_signature, trusted, 1u,
                ed25519_verify_openssl, FirmwareVersion{14, 2}, 1u, 0u, true,
                read_memory, &module_reader, 1024u, 7u);
            expect(streamed_module.accepted &&
                   streamed_module.status == SignedModuleStreamStatus::Verified,
                   "real Ed25519 plus bounded stream digest verification passes");

            const auto substituted_module = verify_signed_module_bytes(
                module_manifest, module_bytes + " changed", "vh-ci-test",
                module_signature, trusted, 1u, ed25519_verify_openssl,
                FirmwareVersion{14, 2}, 1u, 0u, true);
            expect(!substituted_module.accepted &&
                   substituted_module.status == SignedModuleStatus::DigestMismatch,
                   "module substitution fails signed SHA-256 integrity check");
        }
        EVP_MD_CTX_free(module_sign_context);
    }

    EVP_MD_CTX_free(signing_context);
    EVP_PKEY_free(private_key);

    if (failures != 0) {
        std::cerr << failures << " OpenSSL Ed25519 test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "OpenSSL Ed25519 tests passed with an ephemeral CI-only key\n";
    return EXIT_SUCCESS;
}
