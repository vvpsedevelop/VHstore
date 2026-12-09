#include "vh/signature_policy.hpp"

#include <openssl/evp.h>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
int failures = 0;
void expect(bool condition, std::string_view name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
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
