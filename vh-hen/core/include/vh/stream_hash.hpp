#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
namespace vh {
enum class StreamReadResult : std::uint8_t { Data, EndOfStream, Error };
enum class StreamHashStatus : std::uint8_t { Ok, InvalidArgument, ReadError, TooLarge };
using StreamReadCallback = StreamReadResult (*)(
    void* context, std::uint8_t* buffer, std::size_t capacity, std::size_t* bytes_read);
struct StreamHashResult {
    StreamHashStatus status{StreamHashStatus::InvalidArgument};
    std::uint64_t bytes_hashed{0};
    std::string sha256;
};
// Hashes a caller-provided stream using a fixed 4 KiB maximum buffer.
// max_bytes is a hard limit; one extra byte is probed to detect oversize input.
// No filesystem paths or platform-specific storage APIs are accepted.
StreamHashResult sha256_stream(StreamReadCallback reader, void* context,
                               std::uint64_t max_bytes, std::size_t chunk_size = 4096u);
} // namespace vh
