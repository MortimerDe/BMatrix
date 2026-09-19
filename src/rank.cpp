#include "bm/rank.hpp"
#include "backend_ops.hpp"

#include <algorithm>
#include <bit>
#include <limits>
#include <stdexcept>
#include <utility>

namespace bm {
namespace {
constexpr std::size_t word_bits = 64;
constexpr auto        no_pivot = std::numeric_limits<std::size_t>::max();

template <class Matrix> std::size_t rank_impl(const Matrix& matrix) {
    if (matrix.nrows() == 0 || matrix.ncols() == 0)
        return 0;

    RowBasis basis(matrix.ncols());
    for (std::size_t i = 0; i < matrix.nrows() && basis.rank() < matrix.ncols();
         ++i)
        (void)basis.try_insert(matrix.row(i));

    return basis.rank();
}
} // namespace

RowBasis::RowBasis(std::size_t ncols)
    : pivot_offsets_(ncols, no_pivot),
      scratch_(ncols / word_bits + (ncols % word_bits != 0)) {}

RowBasis::RowBasis(RowBasis&& other) noexcept { swap(other); }

RowBasis& RowBasis::operator=(RowBasis other) noexcept {
    swap(other);
    return *this;
}

void RowBasis::swap(RowBasis& other) noexcept {
    pivot_offsets_.swap(other.pivot_offsets_);
    basis_words_.swap(other.basis_words_);
    scratch_.swap(other.scratch_);
    std::swap(rank_, other.rank_);
}

bool RowBasis::try_insert(ConstRowView row) {
    if (row.size() != pivot_offsets_.size())
        throw std::invalid_argument("row width differs from basis width");
    if (rank_ == pivot_offsets_.size())
        return false;

    std::copy(row.words_.begin(), row.words_.end(), scratch_.begin());

    for (std::size_t i = 0; i < scratch_.size();) {
        const auto word = scratch_[i];
        if (word == 0) {
            ++i;
            continue;
        }

        const auto pivot = i * word_bits + std::countr_zero(word);
        auto&      offset = pivot_offsets_[pivot];
        auto       suffix = detail::MutWords(scratch_).subspan(i);

        if (offset == no_pivot) {
            const auto start = basis_words_.size();
            basis_words_.insert(basis_words_.end(), suffix.begin(),
                                suffix.end());
            offset = start;
            ++rank_;
            return true;
        }

        const auto stored =
            detail::Words(basis_words_).subspan(offset, suffix.size());
        // the stored row is zero before the pivot. check this word again after XOR
        detail::backend_ops(suffix.size()).xor_assign(suffix, stored);
    }

    return false;
}

std::size_t rank(const BMatrix& matrix) { return rank_impl(matrix); }
std::size_t rank(const ConstRowsView& rows) { return rank_impl(rows); }
std::size_t rank(const RowsView& rows) { return rank_impl(rows); }
} // namespace bm