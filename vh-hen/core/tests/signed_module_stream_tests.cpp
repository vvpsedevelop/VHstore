#include "vh/signed_module_stream.hpp"
#include "vh/sha256.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

namespace {
int failures = 0;
const std::string* expected_manifest = nullptr;

void expect(bool condition, const char* label) {
    if (!condition) { std::cerr << "FAIL: " << label << '\n'; ++failures; }
}

bool test_verifier(const std::uint8_t* message, std::size_t size,
                   const std::uint8_t* signature,
                   const std::uint8_t* public_key) noexcept {
    if (!message || !signature || !public_key || !expected_manifest ||
        size != expected_manifest->size()) return false;
    for (std::size_t i = 0; i < size; ++i)
        if (message[i] != static_cast<std::uint8_t>((*expected_manifest)[i])) return false;
    return signature[0] == 0x5au && public_key[0] == 0x2au;
}

struct MemoryReader {
    std::string_view bytes;
    std::size_t offset{0};
    bool fail{false};
};

vh::StreamReadResult read_memory(void* opaque, std::uint8_t* buffer,
                                 std::size_t capacity, std::size_t* bytes_read) {
    auto& reader = *static_cast<MemoryReader*>(opaque);
    *bytes_read = 0u;
    if (reader.fail) return vh::StreamReadResult::Error;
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
    const std::string module = "module streamed in bounded chunks";
    const std::string manifest =
        "VH-MANIFEST/1\n"
        "id=sample_diag\n"
        "version=1.2.0\n"
        "firmware_min=14.00\n"
        "firmware_max=14.02\n"
        "sha256=" + sha256_hex(module) + "\n"
        "abi_major=1\n"
        "abi_minor=0\n"
        "capabilities=1\n"
        "auto_start=0\n";
    TrustedSigningKey key{};
    key.key_id = "vh-stream-test";
    key.public_key[0] = 0x2au;
    std::array<std::uint8_t, kEd25519SignatureBytes> signature{};
    signature[0] = 0x5au;
    expected_manifest = &manifest;

    MemoryReader exact{module};
    const auto good = verify_signed_module_stream(
        manifest, key.key_id, signature, &key, 1u, test_verifier,
        FirmwareVersion{14, 2}, 1u, 0u, true,
        read_memory, &exact, 1024u, 5u);
    expect(good.accepted && good.status == SignedModuleStreamStatus::Verified,
           "verify stream signature, metadata, and digest");
    expect(good.stream.bytes_hashed == module.size(),
           "streaming verifier reports exact bytes hashed");

    MemoryReader oversized{module};
    const auto too_large = verify_signed_module_stream(
        manifest, key.key_id, signature, &key, 1u, test_verifier,
        FirmwareVersion{14, 2}, 1u, 0u, true,
        read_memory, &oversized, 4u, 4u);
    expect(!too_large.accepted &&
           too_large.stream.status == StreamHashStatus::TooLarge,
           "hard stream byte limit is enforced");

    MemoryReader failed{module, 0u, true};
    const auto read_error = verify_signed_module_stream(
        manifest, key.key_id, signature, &key, 1u, test_verifier,
        FirmwareVersion{14, 2}, 1u, 0u, true,
        read_memory, &failed, 1024u, 16u);
    expect(!read_error.accepted &&
           read_error.stream.status == StreamHashStatus::ReadError,
           "stream read error fails closed");

    MemoryReader empty{""};
    const auto empty_result = verify_signed_module_stream(
        manifest, key.key_id, signature, &key, 1u, test_verifier,
        FirmwareVersion{14, 2}, 1u, 0u, true,
        read_memory, &empty, 1024u, 16u);
    expect(!empty_result.accepted &&
           empty_result.status == SignedModuleStreamStatus::EmptyModule,
           "empty module stream rejected");

    const auto bad_chunk = verify_signed_module_stream(
        manifest, key.key_id, signature, &key, 1u, test_verifier,
        FirmwareVersion{14, 2}, 1u, 0u, true,
        read_memory, &empty, 1024u, 4097u);
    expect(!bad_chunk.accepted &&
           bad_chunk.stream.status == StreamHashStatus::InvalidArgument,
           "invalid chunk size rejected");

    if (failures) return EXIT_FAILURE;
    std::cout << "All signed module stream tests passed\n";
    return EXIT_SUCCESS;
}
