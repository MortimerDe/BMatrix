#include "bm/multiply.hpp"

#include <bit>
#include <stdexcept>

namespace bm {
BMatrix multiply(const BMatrix& lhs, const BMatrix& rhs) {
    if (lhs.ncols() != rhs.nrows())
        throw std::invalid_argument("matrix dimensions differ");

    BMatrix result(lhs.nrows(), rhs.ncols());
    if (lhs.ncols() == 0 || rhs.ncols() == 0)
        return result;

    constexpr std::size_t word_bits = 64;
    for (std::size_t i = 0; i < lhs.nrows(); ++i) {
        const auto row = lhs.row(i);
        auto       dst = result.row(i);
        for (std::size_t w = 0; w < row.words_.size(); ++w) {
            for (auto bits = row.words_[w]; bits != 0; bits &= bits - 1) {
                auto k = w * word_bits + std::countr_zero(bits);
                dst ^= rhs.row(k);
            }
        }
    }

    return result;
}
} // namespace bm