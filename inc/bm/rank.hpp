#pragma once

#include "bm/matrix.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace bm {
// GF(2) row basis. add one row at a time, all with the same width
class RowBasis {
public:
    explicit RowBasis(std::size_t ncols);

    // Builds a basis for the nullspace (kernel) of the matrix.
    // Each row of the result is a solution to Ax=0.
    // All other solutions can be obtained as XOR-combinations of these rows.
    BMatrix nullspace_basis() const;

    RowBasis(const RowBasis&) = default;
    RowBasis(RowBasis&& other) noexcept;
    RowBasis& operator=(RowBasis other) noexcept;

    // true if the rank grew. throws if the row width differs
    [[nodiscard]] bool try_insert(ConstRowView row);
    std::size_t        rank() const noexcept { return rank_; }

private:
    friend class RowSpaceSolver;

    template <class ApplyPivot>
    std::size_t reduce(std::span<std::uint64_t> words,
                       ApplyPivot               apply_pivot) const;

    void store_pivot(std::size_t pivot, std::span<const std::uint64_t> words);

    void swap(RowBasis& other) noexcept;

    // pivot column -> offset in basis_words_
    // stored rows start at the word with the pivot
    std::vector<std::size_t>   pivot_offsets_;
    std::vector<std::uint64_t> basis_words_;
    std::vector<std::uint64_t> scratch_;
    std::size_t                rank_ = 0;
};

class RowSpaceSolver {
public:
    explicit RowSpaceSolver(const BMatrix& matrix);
    RowSpaceSolver(const RowSpaceSolver&) = default;
    RowSpaceSolver(RowSpaceSolver&& other) noexcept;
    RowSpaceSolver& operator=(RowSpaceSolver other) noexcept;

    [[nodiscard]] std::optional<BRow> coordinates(ConstRowView target) const;

private:
    RowBasis                 basis_;
    std::vector<std::size_t> pivot_mask_indices_;
    std::vector<BRow>        pivot_masks_;
    std::size_t              nrows_;
};

std::size_t rank(const BMatrix& matrix);
std::size_t rank(const ConstRowsView& rows);
std::size_t rank(const RowsView& rows);
} // namespace bm
