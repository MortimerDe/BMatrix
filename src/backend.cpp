#include "backend_ops.hpp"
#include "bm/scalar.hpp"

#include <atomic>
#include <bit>

namespace bm {
namespace {
using detail::BackendOps;
using detail::MutWords;
using detail::Words;

void scalar_xor_assign(MutWords lhs, Words rhs) noexcept {
    for (std::size_t i = 0; i < lhs.size(); ++i)
        lhs[i] ^= rhs[i];
}

std::size_t scalar_xor_weight(Words lhs, Words rhs) noexcept {
    std::size_t total = 0;
    for (std::size_t i = 0; i < lhs.size(); ++i)
        total += std::popcount(lhs[i] ^ rhs[i]);
    return total;
}

std::size_t scalar_xor_assign_weight(MutWords lhs, Words rhs) noexcept {
    std::size_t total = 0;
    for (std::size_t i = 0; i < lhs.size(); ++i) {
        lhs[i] ^= rhs[i];
        total += std::popcount(lhs[i]);
    }
    return total;
}

} // namespace

namespace detail {
constexpr BackendOps scalar_ops{
    Backend::scalar,   scalar::weight,           scalar_xor_assign,
    scalar_xor_weight, scalar_xor_assign_weight,
};
}

namespace {

const BackendOps* find_ops(Backend value) noexcept {
    switch (value) {
    case Backend::scalar:
        return &detail::scalar_ops;
    case Backend::avx2:
        return detail::avx2_ops();
    case Backend::avx512:
        return detail::avx512_ops();
    }
    return nullptr;
}

const BackendOps* automatic_ops() noexcept {
    if (const auto* ops = find_ops(Backend::avx512))
        return ops;
    if (const auto* ops = find_ops(Backend::avx2))
        return ops;
    return &detail::scalar_ops;
}

std::atomic<const BackendOps*>& active_ops() noexcept {
    static std::atomic<const BackendOps*> ops{automatic_ops()};
    return ops;
}
} // namespace

Backend backend() noexcept { return detail::backend_ops().curr; }

bool backend_available(Backend value) noexcept {
    return find_ops(value) != nullptr;
}

bool set_backend(Backend value) noexcept {
    const auto* ops = find_ops(value);
    if (!ops)
        return false;

    active_ops().store(ops, std::memory_order_relaxed);
    return true;
}

void reset_backend() noexcept {
    active_ops().store(automatic_ops(), std::memory_order_relaxed);
}

namespace detail {
const BackendOps& backend_ops() noexcept {
    return *active_ops().load(std::memory_order_relaxed);
}
} // namespace detail
} // namespace bm