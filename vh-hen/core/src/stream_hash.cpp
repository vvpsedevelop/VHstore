#include "vh/stream_hash.hpp"
#include "vh/sha256.hpp"
#include <array>
#include <string_view>
namespace vh {
namespace { constexpr std::size_t kMaxChunkSize = 4096u; }
StreamHashResult sha256_stream(StreamReadCallback reader, void* context,
                               std::uint64_t max_bytes, std::size_t chunk_size) {
    StreamHashResult result;
    if (reader == nullptr || chunk_size == 0u || chunk_size > kMaxChunkSize) {
        result.status = StreamHashStatus::InvalidArgument;
        return result;
    }
    Sha256Context hash;
    std::array<std::uint8_t, kMaxChunkSize> buffer{};
    for (;;) {
        const std::uint64_t remaining = max_bytes - result.bytes_hashed;
        const std::size_t capacity = remaining < chunk_size
            ? static_cast<std::size_t>(remaining + 1u) : chunk_size;
        std::size_t bytes_read = 0u;
        const auto read_result = reader(context, buffer.data(), capacity, &bytes_read);
        if (read_result == StreamReadResult::EndOfStream) {
            if (bytes_read != 0u) { result.status = StreamHashStatus::ReadError; return result; }
            result.status = StreamHashStatus::Ok;
            result.sha256 = hash.finalize();
            return result;
        }
        if (read_result != StreamReadResult::Data || bytes_read == 0u || bytes_read > capacity) {
            result.status = StreamHashStatus::ReadError;
            return result;
        }
        if (static_cast<std::uint64_t>(bytes_read) > remaining) {
            result.status = StreamHashStatus::TooLarge;
            return result;
        }
        const auto* chars = reinterpret_cast<const char*>(buffer.data());
        if (!hash.update(std::string_view(chars, bytes_read))) {
            result.status = StreamHashStatus::ReadError;
            return result;
        }
        result.bytes_hashed += static_cast<std::uint64_t>(bytes_read);
    }
}
} // namespace vh
