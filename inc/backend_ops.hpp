#pragma once

#include "bm/backend.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

namespace bm::detail {
using Words = std::span<const std::uint64_t>;
using MutWords = std::span<std::uint64_t>;

struct BackendOps {
    Backend curr;
    std::size_t (*weight)(Words) noexcept;
    void (*xor_assign)(MutWords, Words) noexcept;
    std::size_t (*xor_weight)(Words, Words) noexcept;
    std::size_t (*xor_assign_weight)(MutWords, Words) noexcept;
};

inline constexpr std::size_t avx2_block_words = 4;
inline constexpr std::size_t avx512_block_words = 8;

const BackendOps& backend_ops(std::size_t word_count) noexcept;

extern const BackendOps scalar_ops;
const BackendOps*       avx2_ops() noexcept;
const BackendOps*       avx512_ops() noexcept;
} // namespace bm::detail