#pragma once

namespace bm {
enum class Backend { scalar, avx2, avx512 };

Backend            backend() noexcept;
bool               backend_available(Backend value) noexcept;
[[nodiscard]] bool set_backend(Backend value) noexcept;
void               reset_backend() noexcept;
} // namespace bm