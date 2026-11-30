#include "backend_ops.hpp"

#if defined(__x86_64__) || defined(_M_X64)
#if defined(__GNUC__) || defined(__clang__)
#define BM_AVX2_TARGET [[gnu::target("avx2")]]
#define BM_AVX2_INLINE [[gnu::target("avx2")]] inline
#elif defined(_MSC_VER)
#define BM_AVX2_TARGET __declspec(noinline)
#define BM_AVX2_INLINE __forceinline
#include <intrin.h>
#endif
#endif

#ifdef BM_AVX2_TARGET
#include <immintrin.h>
#endif

namespace bm::detail {
#ifdef BM_AVX2_TARGET
namespace {
constexpr std::size_t block_words = avx2_block_words;

BM_AVX2_INLINE __m256i load_block(Words words, std::size_t i) noexcept {
    return _mm256_loadu_si256(
        reinterpret_cast<const __m256i*>(words.data() + i));
}

BM_AVX2_INLINE void
store_block(MutWords words, std::size_t i, __m256i block) noexcept {
    _mm256_storeu_si256(reinterpret_cast<__m256i*>(words.data() + i), block);
}

// look up the bit count for each 4-bit half, then sum per word
BM_AVX2_INLINE __m256i count_bits(__m256i block) noexcept {
    const auto table = _mm256_broadcastsi128_si256(
        _mm_setr_epi8(0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4));
    const auto mask = _mm256_set1_epi8(0x0f);
    const auto lo = _mm256_and_si256(block, mask);
    const auto hi = _mm256_and_si256(_mm256_srli_epi16(block, 4), mask);
    const auto bytes = _mm256_add_epi8(_mm256_shuffle_epi8(table, lo),
                                       _mm256_shuffle_epi8(table, hi));
    return _mm256_sad_epu8(bytes, _mm256_setzero_si256());
}

BM_AVX2_INLINE std::size_t sum_counts(__m256i counts) noexcept {
    std::uint64_t lanes[block_words];
    store_block(lanes, 0, counts);
    return lanes[0] + lanes[1] + lanes[2] + lanes[3];
}

BM_AVX2_TARGET std::size_t weight(Words words) noexcept {
    auto        counts = _mm256_setzero_si256();
    std::size_t i = 0;
    for (; words.size() - i >= block_words; i += block_words)
        counts = _mm256_add_epi64(counts, count_bits(load_block(words, i)));

    return sum_counts(counts) + scalar_ops.weight(words.subspan(i));
}

BM_AVX2_TARGET void xor_assign(MutWords lhs, Words rhs) noexcept {
    std::size_t i = 0;
    for (; lhs.size() - i >= block_words; i += block_words) {
        const auto block =
            _mm256_xor_si256(load_block(lhs, i), load_block(rhs, i));
        store_block(lhs, i, block);
    }
    scalar_ops.xor_assign(lhs.subspan(i), rhs.subspan(i));
}

BM_AVX2_TARGET std::size_t xor_weight(Words lhs, Words rhs) noexcept {
    auto        counts = _mm256_setzero_si256();
    std::size_t i = 0;
    for (; lhs.size() - i >= block_words; i += block_words) {
        const auto block =
            _mm256_xor_si256(load_block(lhs, i), load_block(rhs, i));
        counts = _mm256_add_epi64(counts, count_bits(block));
    }
    return sum_counts(counts) +
           scalar_ops.xor_weight(lhs.subspan(i), rhs.subspan(i));
}

BM_AVX2_TARGET std::size_t xor_assign_weight(MutWords lhs, Words rhs) noexcept {
    auto        counts = _mm256_setzero_si256();
    std::size_t i = 0;
    for (; lhs.size() - i >= block_words; i += block_words) {
        const auto block =
            _mm256_xor_si256(load_block(lhs, i), load_block(rhs, i));
        store_block(lhs, i, block);
        counts = _mm256_add_epi64(counts, count_bits(block));
    }
    return sum_counts(counts) +
           scalar_ops.xor_assign_weight(lhs.subspan(i), rhs.subspan(i));
}

constexpr BackendOps ops{
    Backend::avx2, weight, xor_assign, xor_weight, xor_assign_weight,
};

bool supports_avx2() noexcept {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_cpu_supports("avx2");
#else
    int regs[4];
    __cpuid(regs, 0);
    if (regs[0] < 7)
        return false;

    __cpuid(regs, 1);
    constexpr int      osxsave_avx = (1 << 27) | (1 << 28);
    constexpr unsigned xmm_ymm = 0x6;
    if ((regs[2] & osxsave_avx) != osxsave_avx ||
        (_xgetbv(0) & xmm_ymm) != xmm_ymm)
        return false;

    __cpuidex(regs, 7, 0);
    return (regs[1] & (1 << 5)) != 0;
#endif
}
} // namespace
#endif

const BackendOps* avx2_ops() noexcept {
#ifdef BM_AVX2_TARGET
    static const bool available = supports_avx2();
    if (available)
        return &ops;
#endif
    return nullptr;
}
} // namespace bm::detail