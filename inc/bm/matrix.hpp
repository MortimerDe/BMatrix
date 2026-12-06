#pragma once

#include "bm/multiply.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace bm {

class BMatrix;
class RowView;
class ConstRowsView;
class RowsView;
class BRow;

// borrows one row. keep its storage valid
class ConstRowView {
public:
    std::size_t size() const noexcept { return nbits_; }
    bool        get(std::size_t j) const;
    std::size_t weight() const noexcept;
    std::size_t xor_weight(ConstRowView rhs) const;

private:
    friend class BMatrix;
    friend class BRow;
    friend class RowView;
    friend class RowBasis;
    friend class RowSpaceSolver;
    friend BMatrix multiply(const BMatrix& lhs, const BMatrix& rhs);
    friend BRow    combine_rows(const BMatrix& matrix, ConstRowView mask);

    ConstRowView(std::span<const std::uint64_t> words,
                 std::size_t                    nbits) noexcept
        : words_(words), nbits_(nbits) {}

    std::span<const std::uint64_t> words_;
    std::size_t                    nbits_;
};

// writes go back to the original row
class RowView {
public:
    operator ConstRowView() const noexcept { return {words_, nbits_}; }

    std::size_t size() const noexcept { return nbits_; }
    bool        get(std::size_t j) const { return ConstRowView(*this).get(j); }
    void        set(std::size_t j, bool bit);
    std::size_t weight() const noexcept { return ConstRowView(*this).weight(); }

    RowView     operator^=(ConstRowView rhs);
    std::size_t xor_assign_weight(ConstRowView rhs);

private:
    friend class BMatrix;
    friend class BRow;

    RowView(std::span<std::uint64_t> words, std::size_t nbits) noexcept
        : words_(words), nbits_(nbits) {}

    std::span<std::uint64_t> words_;
    std::size_t              nbits_;
};

// owns one packed row
class BRow {
public:
    explicit BRow(std::size_t nbits);

    BRow(const BRow&) = default;
    BRow& operator=(const BRow&) = default;
    BRow(BRow&& other) noexcept;
    BRow& operator=(BRow&& other) noexcept;

    RowView      view() & noexcept { return {words_, nbits_}; }
    ConstRowView view() const& noexcept { return {words_, nbits_}; }
    ConstRowView view() const&& = delete;

    std::size_t size() const noexcept { return nbits_; }
    bool        get(std::size_t j) const { return view().get(j); }
    void        set(std::size_t j, bool bit) { view().set(j, bit); }
    std::size_t weight() const noexcept { return view().weight(); }

    BRow& operator^=(ConstRowView rhs) & {
        view() ^= rhs;
        return *this;
    }

private:
    std::vector<std::uint64_t> words_;
    std::size_t                nbits_;
};

class ConstColumnView {
public:
    std::size_t size() const noexcept;
    bool        get(std::size_t i) const;

private:
    friend class BMatrix;

    ConstColumnView(const BMatrix& matrix, std::size_t column) noexcept
        : matrix_(&matrix), column_(column) {}

    const BMatrix* matrix_;
    std::size_t    column_;
};

// rows in order, each starting at a new 64-bit word
// column 0 is bit 0 of the first word. padding stays zero
class BMatrix {
public:
    BMatrix(std::size_t nrows, std::size_t ncols);
    static BMatrix identity(std::size_t n);

    BMatrix(const BMatrix&) = default;
    BMatrix& operator=(const BMatrix&) = default;
    BMatrix(BMatrix&& other) noexcept;
    BMatrix& operator=(BMatrix&& other) noexcept;

    std::size_t nrows() const noexcept { return nrows_; }
    std::size_t ncols() const noexcept { return ncols_; }

    RowView      row(std::size_t i) &;
    ConstRowView row(std::size_t i) const&;
    ConstRowView row(std::size_t i) const&& = delete;

    // consecutive rows starting at first
    RowsView      rows(std::size_t first, std::size_t count) &;
    ConstRowsView rows(std::size_t first, std::size_t count) const&;
    ConstRowsView rows(std::size_t first, std::size_t count) const&& = delete;

    // copies ids and keeps their order and duplicates
    RowsView      select(std::span<const std::size_t> ids) &;
    ConstRowsView select(std::span<const std::size_t> ids) const&;
    ConstRowsView select(std::span<const std::size_t> ids) const&& = delete;

    bool        get(std::size_t i, std::size_t j) const;
    void        set(std::size_t i, std::size_t j, bool bit);
    void        xor_rows(std::size_t dst, std::size_t src);
    std::size_t weight() const noexcept;
    void        swap_rows(std::size_t i, std::size_t j);

    ConstColumnView column(std::size_t j) const&;
    ConstColumnView column(std::size_t j) const&& = delete;

private:
    friend class ConstRowsView;

    std::vector<std::uint64_t> words_;
    std::size_t                nrows_;
    std::size_t                ncols_;
};

// borrows rows from the source matrix by index
class ConstRowsView {
public:
    std::size_t nrows() const noexcept;
    std::size_t ncols() const noexcept { return matrix_->ncols(); }

    ConstRowView row(std::size_t i) const;
    bool get(std::size_t i, std::size_t j) const { return row(i).get(j); }
    std::size_t weight() const noexcept;
    // copies the selected rows into a new matrix
    BMatrix materialize() const;

private:
    friend class BMatrix;
    friend class RowsView;

    struct Selection {
        Selection(std::size_t first, std::size_t count) noexcept;
        explicit Selection(std::span<const std::size_t> indices);

        std::size_t size() const noexcept;
        std::size_t source_index(std::size_t i) const;

        std::optional<std::vector<std::size_t>> ids;
        std::size_t                             first = 0;
        std::size_t                             count = 0;
    };

    ConstRowsView(const BMatrix& matrix,
                  std::size_t    first,
                  std::size_t    count) noexcept;
    ConstRowsView(const BMatrix& matrix, std::span<const std::size_t> ids);

    std::span<const std::uint64_t> window_words() const noexcept;

    Selection      selection_;
    const BMatrix* matrix_;
};

// writes go back to the source matrix
class RowsView {
public:
    std::size_t nrows() const noexcept { return read_only_.nrows(); }
    std::size_t ncols() const noexcept { return read_only_.ncols(); }

    RowView      row(std::size_t i);
    ConstRowView row(std::size_t i) const { return read_only_.row(i); }
    bool         get(std::size_t i, std::size_t j) const {
        return read_only_.get(i, j);
    }
    void set(std::size_t i, std::size_t j, bool bit) { row(i).set(j, bit); }
    // dst and src must refer to different rows in the source matrix
    void xor_rows(std::size_t dst, std::size_t src);

    std::size_t weight() const noexcept { return read_only_.weight(); }
    BMatrix     materialize() const { return read_only_.materialize(); }

private:
    friend class BMatrix;

    RowsView(BMatrix& matrix, ConstRowsView read_only) noexcept;

    ConstRowsView read_only_;
    BMatrix*      matrix_;
};

inline std::size_t xor_weight(ConstRowView lhs, ConstRowView rhs) {
    return lhs.xor_weight(rhs);
}

inline std::size_t xor_assign_weight(RowView lhs, ConstRowView rhs) {
    return lhs.xor_assign_weight(rhs);
}

BMatrix transpose(const BMatrix& matrix);

} // namespace bm
