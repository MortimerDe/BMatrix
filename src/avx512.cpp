#include "backend_ops.hpp"

#if defined(__x86_64__) || defined(_M_X64)
#if defined(__GNUC__) || defined(__clang__)
#define BM_AVX512_TARGET [[gnu::target("avx512f,avx512vpopcntdq")]]
#define BM_AVX512_INLINE [[gnu::target("avx512f,avx512vpopcntdq")]] inline
#elif defined(_MSC_VER)
#define BM_AVX512_TARGET __declspec(noinline)
#define BM_AVX512_INLINE __forceinline
#include <intrin.h>
#endif
#endif

#ifdef BM_AVX512_TARGET
#include <immintrin.h>
#endif

namespace bm::detail {
#ifdef BM_AVX512_TARGET
namespace {
constexpr std::size_t block_words = avx512_block_words;

BM_AVX512_INLINE __m512i load_block(Words words, std::size_t i) noexcept {
    return _mm512_loadu_si512(words.data() + i);
}

BM_AVX512_INLINE void
store_block(MutWords words, std::size_t i, __m512i block) noexcept {
    _mm512_storeu_si512(words.data() + i, block);
}

BM_AVX512_INLINE std::size_t sum_counts(__m512i counts) noexcept {
    return static_cast<std::size_t>(_mm512_reduce_add_epi64(counts));
}

BM_AVX512_TARGET std::size_t weight(Words words) noexcept {
    auto        counts = _mm512_setzero_si512();
    std::size_t i = 0;
    for (; words.size() - i >= block_words; i += block_words) {
        const auto block = load_block(words, i);
        counts = _mm512_add_epi64(counts, _mm512_popcnt_epi64(block));
    }

    return sum_counts(counts) + scalar_ops.weight(words.subspan(i));
}

BM_AVX512_TARGET void xor_assign(MutWords lhs, Words rhs) noexcept {
    std::size_t i = 0;
    for (; lhs.size() - i >= block_words; i += block_words) {
        const auto block =
            _mm512_xor_si512(load_block(lhs, i), load_block(rhs, i));
        store_block(lhs, i, block);
    }
    scalar_ops.xor_assign(lhs.subspan(i), rhs.subspan(i));
}

BM_AVX512_TARGET std::size_t xor_weight(Words lhs, Words rhs) noexcept {
    auto        counts = _mm512_setzero_si512();
    std::size_t i = 0;
    for (; lhs.size() - i >= block_words; i += block_words) {
        const auto block =
            _mm512_xor_si512(load_block(lhs, i), load_block(rhs, i));
        counts = _mm512_add_epi64(counts, _mm512_popcnt_epi64(block));
    }
    return sum_counts(counts) +
           scalar_ops.xor_weight(lhs.subspan(i), rhs.subspan(i));
}

BM_AVX512_TARGET std::size_t xor_assign_weight(MutWords lhs, Words rhs) noexcept {
    auto        counts = _mm512_setzero_si512();
    std::size_t i = 0;
    for (; lhs.size() - i >= block_words; i += block_words) {
        const auto block =
            _mm512_xor_si512(load_block(lhs, i), load_block(rhs, i));
        store_block(lhs, i, block);
        counts = _mm512_add_epi64(counts, _mm512_popcnt_epi64(block));
    }
    return sum_counts(counts) +
           scalar_ops.xor_assign_weight(lhs.subspan(i), rhs.subspan(i));
}

constexpr BackendOps ops{
    Backend::avx512, weight, xor_assign, xor_weight, xor_assign_weight,
};

bool supports_avx512() noexcept {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_cpu_supports("avx512f") &&
           __builtin_cpu_supports("avx512vpopcntdq");
#else
    int regs[4];
    __cpuid(regs, 0);
    if (regs[0] < 7)
        return false;

    __cpuid(regs, 1);
    constexpr int      osxsave_avx = (1 << 27) | (1 << 28);
    constexpr unsigned vector_state = 0xe6; // XMM, YMM, opmask and ZMM.
    if ((regs[2] & osxsave_avx) != osxsave_avx ||
        (_xgetbv(0) & vector_state) != vector_state)
        return false;

    __cpuidex(regs, 7, 0);
    constexpr int avx512f = 1 << 16;
    constexpr int avx512_vpopcntdq = 1 << 14;
    return (regs[1] & avx512f) != 0 && (regs[2] & avx512_vpopcntdq) != 0;
#endif
}
} // namespace
#endif

const BackendOps* avx512_ops() noexcept {
#ifdef BM_AVX512_TARGET
    static const bool available = supports_avx512();
    if (available)
        return &ops;
#endif
    return nullptr;
}
} // namespace bm::detail
