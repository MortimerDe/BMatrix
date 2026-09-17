#pragma once

#include <cstddef>

namespace bm {
enum class Backend { scalar, avx2, avx512 };

// returns the forced backend or the first available backend by priority
Backend backend() noexcept;
// returns the backend for an operation on this many packed 64-bit words
Backend            backend_for_words(std::size_t word_count) noexcept;
bool               backend_available(Backend value) noexcept;
[[nodiscard]] bool set_backend(Backend value) noexcept;
void               reset_backend() noexcept;
} // namespace bm