#pragma once

#include <string>
#include <string_view>

namespace vh {

// Computes SHA-256 over the exact byte sequence in data.
// The returned lowercase hexadecimal digest is 64 characters.
std::string sha256_hex(std::string_view data);

} // namespace vh
