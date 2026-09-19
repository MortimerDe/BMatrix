#pragma once

#include <cstddef>

namespace bm {
enum class Backend { scalar, avx2, avx512 };

// forced backend or the preferred one in auto mode
Backend backend() noexcept;
// backend for word_count packed 64-bit words
Backend            backend_for_words(std::size_t word_count) noexcept;
bool               backend_available(Backend value) noexcept;
// force a backend for the whole library. false if unavailable
[[nodiscard]] bool set_backend(Backend value) noexcept;
// go back to auto
void               reset_backend() noexcept;
} // namespace bm