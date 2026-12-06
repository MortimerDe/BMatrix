#include "bm/rank.hpp"
#include "backend_ops.hpp"
#include "bm/matrix.hpp"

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
        // the stored row is zero before the pivot. check this word again after
        // XOR
        detail::backend_ops(suffix.size()).xor_assign(suffix, stored);
    }

    return false;
}

BMatrix RowBasis::nullspace_basis() const {
    const auto width = pivot_offsets_.size();
    if (rank_ == 0)
        return BMatrix::identity(width);

    // The number of basis vectors in the null space equals the number of
    // variables minus the rank
    BMatrix result(width - rank_, width);
    if (result.nrows() == 0)
        return result;

    std::vector<std::size_t> pivots;
    pivots.reserve(rank_);
    for (std::size_t j = width; j != 0;) {
        --j;
        if (pivot_offsets_[j] != no_pivot)
            pivots.push_back(j);
    }

    const detail::Words equations(basis_words_);
    std::size_t         next_row = 0;
    for (std::size_t free_col = 0; free_col < width; ++free_col) {
        if (pivot_offsets_[free_col] != no_pivot)
            continue;

        auto solution = result.row(next_row++);
        solution.set(free_col, true);
        const auto solution_words = ConstRowView(solution).words_;

        for (auto pivot : pivots) {
            const auto solution_suffix =
                solution_words.subspan(pivot / word_bits);
            const auto equation = equations.subspan(pivot_offsets_[pivot],
                                                    solution_suffix.size());

            // Hacker's Delight, 2nd ed., §5-2 "Parity".
            std::uint64_t folded = 0;
            for (std::size_t w = 0; w < solution_suffix.size(); ++w)
                folded ^= equation[w] & solution_suffix[w];

            if ((std::popcount(folded) & 1) != 0)
                solution.set(pivot, true);
        }
    }

    return result;
}

std::size_t rank(const BMatrix& matrix) { return rank_impl(matrix); }
std::size_t rank(const ConstRowsView& rows) { return rank_impl(rows); }
std::size_t rank(const RowsView& rows) { return rank_impl(rows); }
} // namespace bm
