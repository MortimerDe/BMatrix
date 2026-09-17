#pragma once

#include "bm/matrix.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace bm {
class RowBasis {
public:
    explicit RowBasis(std::size_t ncols);

    RowBasis(const RowBasis&) = default;
    RowBasis(RowBasis&& other) noexcept;
    RowBasis& operator=(RowBasis other) noexcept;

    [[nodiscard]] bool try_insert(ConstRowView row);
    std::size_t        rank() const noexcept { return rank_; }

private:
    void swap(RowBasis& other) noexcept;

    std::vector<std::size_t>   pivot_offsets_;
    std::vector<std::uint64_t> basis_words_;
    std::vector<std::uint64_t> scratch_;
    std::size_t                rank_ = 0;
};

std::size_t rank(const BMatrix& matrix);
std::size_t rank(const ConstRowsView& rows);
std::size_t rank(const RowsView& rows);
} // namespace bm