#pragma once
#include "vh/runtime_status.hpp"
#include <cstddef>
namespace vh {
// Writes a stable, bounded key=value diagnostic document into caller storage.
// Returns false on invalid arguments or insufficient capacity. On failure,
// written is zero and the destination is left as an empty string when possible.
bool format_runtime_diagnostics(const RuntimeStatusSnapshot& snapshot,
                                char* destination,
                                std::size_t capacity,
                                std::size_t& written) noexcept;
} // namespace vh
