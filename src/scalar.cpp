#include "bm/scalar.hpp"

#include <bit>

namespace bm::scalar {
std::size_t weight(std::span<const std::uint64_t> words) noexcept {
    std::size_t w = 0;
    for (const auto word : words) {
        w += std::popcount(word);
    }
    return w;
}

} // namespace bm::scalar