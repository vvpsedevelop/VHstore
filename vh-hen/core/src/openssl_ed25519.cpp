#include "vh/signature_policy.hpp"

#include <openssl/evp.h>

namespace vh {

bool ed25519_verify_openssl(
    const std::uint8_t* message,
    std::size_t message_size,
    const std::uint8_t* signature,
    const std::uint8_t* public_key) noexcept {
    if (message == nullptr || message_size == 0u ||
        signature == nullptr || public_key == nullptr) {
        return false;
    }

    EVP_PKEY* key = EVP_PKEY_new_raw_public_key(
        EVP_PKEY_ED25519, nullptr, public_key, kEd25519PublicKeyBytes);
    if (key == nullptr) return false;

    EVP_MD_CTX* context = EVP_MD_CTX_new();
    if (context == nullptr) {
        EVP_PKEY_free(key);
        return false;
    }

    const bool initialized =
        EVP_DigestVerifyInit(context, nullptr, nullptr, nullptr, key) == 1;
    const bool verified = initialized &&
        EVP_DigestVerify(context, signature, kEd25519SignatureBytes,
                         message, message_size) == 1;

    EVP_MD_CTX_free(context);
    EVP_PKEY_free(key);
    return verified;
}

} // namespace vh
