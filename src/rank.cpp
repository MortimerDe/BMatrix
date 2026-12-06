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

template <class ApplyPivot>
std::size_t RowBasis::reduce(std::span<std::uint64_t> words,
                             ApplyPivot               apply_pivot) const {
    for (std::size_t i = 0; i < words.size();) {
        const auto word = words[i];
        if (word == 0) {
            ++i;
            continue;
        }

        const auto pivot = i * word_bits + std::countr_zero(word);
        const auto offset = pivot_offsets_[pivot];
        if (offset == no_pivot)
            return pivot;

        auto       suffix = words.subspan(i);
        const auto stored =
            detail::Words(basis_words_).subspan(offset, suffix.size());
        detail::backend_ops(suffix.size()).xor_assign(suffix, stored);
        apply_pivot(pivot);
    }

    return no_pivot;
}

void RowBasis::store_pivot(std::size_t                    pivot,
                           std::span<const std::uint64_t> words) {
    const auto suffix = words.subspan(pivot / word_bits);
    const auto offset = basis_words_.size();
    basis_words_.insert(basis_words_.end(), suffix.begin(), suffix.end());
    pivot_offsets_[pivot] = offset;
    ++rank_;
}

bool RowBasis::try_insert(ConstRowView row) {
    if (row.size() != pivot_offsets_.size())
        throw std::invalid_argument("row width differs from basis width");
    if (rank_ == pivot_offsets_.size())
        return false;

    std::copy(row.words_.begin(), row.words_.end(), scratch_.begin());
    const auto pivot = reduce(scratch_, [](std::size_t) {});
    if (pivot == no_pivot)
        return false;

    store_pivot(pivot, scratch_);
    return true;
}

RowSpaceSolver::RowSpaceSolver(const BMatrix& matrix)
    : basis_(matrix.ncols()), pivot_mask_indices_(matrix.ncols()),
      nrows_(matrix.nrows()) {
    std::vector<std::size_t> used_masks;
    for (std::size_t i = 0; i < nrows_ && basis_.rank() < matrix.ncols(); ++i) {
        const auto row = matrix.row(i);
        std::copy(row.words_.begin(), row.words_.end(),
                  basis_.scratch_.begin());

        used_masks.clear();
        const auto pivot = basis_.reduce(basis_.scratch_, [&](std::size_t col) {
            used_masks.push_back(pivot_mask_indices_[col]);
        });
        if (pivot == no_pivot)
            continue;

        BRow mask(nrows_);
        mask.set(i, true);
        for (auto index : used_masks)
            mask ^= pivot_masks_[index].view();

        basis_.store_pivot(pivot, basis_.scratch_);
        pivot_mask_indices_[pivot] = pivot_masks_.size();
        pivot_masks_.push_back(std::move(mask));
    }
}

RowSpaceSolver::RowSpaceSolver(RowSpaceSolver&& other) noexcept
    : basis_(std::move(other.basis_)),
      pivot_mask_indices_(std::move(other.pivot_mask_indices_)),
      pivot_masks_(std::move(other.pivot_masks_)),
      nrows_(std::exchange(other.nrows_, 0)) {}

RowSpaceSolver& RowSpaceSolver::operator=(RowSpaceSolver other) noexcept {
    basis_.swap(other.basis_);
    pivot_mask_indices_.swap(other.pivot_mask_indices_);
    pivot_masks_.swap(other.pivot_masks_);
    std::swap(nrows_, other.nrows_);
    return *this;
}

std::optional<BRow> RowSpaceSolver::coordinates(ConstRowView target) const {
    if (target.size() != basis_.pivot_offsets_.size())
        throw std::invalid_argument("target width differs from matrix width");

    std::vector<std::uint64_t> work(target.words_.begin(), target.words_.end());
    BRow                       mask(nrows_);
    const auto pivot = basis_.reduce(work, [&](std::size_t col) {
        mask ^= pivot_masks_[pivot_mask_indices_[col]].view();
    });
    if (pivot != no_pivot)
        return std::nullopt;

    return mask;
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
