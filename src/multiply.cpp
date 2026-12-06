#include "bm/multiply.hpp"

#include <bit>
#include <cstdint>
#include <span>
#include <stdexcept>

namespace bm {
namespace {
void xor_selected_rows(RowView                        dst,
                       const BMatrix&                 matrix,
                       std::span<const std::uint64_t> mask_words) {
    const std::size_t word_bits = 64;
    for (std::size_t w = 0; w < mask_words.size(); ++w) {
        for (auto bits = mask_words[w]; bits != 0; bits &= bits - 1) {
            const auto i = w * word_bits + std::countr_zero(bits);
            dst ^= matrix.row(i);
        }
    }
}
} // namespace

BRow combine_rows(const BMatrix& matrix, ConstRowView mask) {
    if (mask.size() != matrix.nrows())
        throw std::invalid_argument(
            "row mask size differs from matrix row count");

    BRow res(matrix.ncols());
    if (matrix.ncols() != 0)
        xor_selected_rows(res.view(), matrix, mask.words_);
    return res;
}

BMatrix multiply(const BMatrix& lhs, const BMatrix& rhs) {
    if (lhs.ncols() != rhs.nrows())
        throw std::invalid_argument("matrix dimensions differ");

    BMatrix result(lhs.nrows(), rhs.ncols());
    if (lhs.ncols() == 0 || rhs.ncols() == 0)
        return result;

    for (std::size_t i = 0; i < lhs.nrows(); ++i)
        xor_selected_rows(result.row(i), rhs, lhs.row(i).words_);

    return result;
}
} // namespace bm
