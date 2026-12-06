#include "bm/matrix.hpp"
// #include "bm/scalar.hpp"
#include "backend_ops.hpp"

#include <algorithm>
// #include <bit>
#include <limits>
#include <stdexcept>
#include <utility>

namespace bm {
namespace {

constexpr std::size_t word_bits = 64;

std::size_t words_for(std::size_t nbits) noexcept {
    return nbits / word_bits + (nbits % word_bits != 0);
}

void check_matrix_size(std::size_t nrows, std::size_t ncols) {
    auto max = std::numeric_limits<std::size_t>::max();
    if (ncols != 0 && nrows > max / ncols) {
        throw std::length_error("matrix has too many bits");
    }
}

std::size_t matrix_word_count(std::size_t nrows, std::size_t ncols) {
    check_matrix_size(nrows, ncols);
    return nrows * words_for(ncols);
}

void check_row_index(std::size_t i, std::size_t nrows) {
    if (i >= nrows) {
        throw std::out_of_range("row index out of range");
    }
}

void check_bit_index(std::size_t j, std::size_t nbits) {
    if (j >= nbits) {
        throw std::out_of_range("bit index out of range");
    }
}

void check_same_size(ConstRowView lhs, ConstRowView rhs) {
    if (lhs.size() != rhs.size()) {
        throw std::invalid_argument("row sizes differ");
    }
}

} // namespace

bool ConstRowView::get(std::size_t j) const {
    check_bit_index(j, nbits_);
    std::size_t word_idx = j / word_bits;
    std::size_t bit_idx = j % word_bits;
    return (words_[word_idx] >> bit_idx) & 1;
}

std::size_t ConstRowView::weight() const noexcept {
    return detail::backend_ops(words_.size()).weight(words_);
}

std::size_t ConstRowView::xor_weight(ConstRowView rhs) const {
    check_same_size(*this, rhs);
    return detail::backend_ops(words_.size()).xor_weight(words_, rhs.words_);
}

void RowView::set(std::size_t j, bool bit) {
    check_bit_index(j, nbits_);
    auto& word = words_[j / word_bits];
    auto  mask = std::uint64_t{1} << (j % word_bits);
    if (bit) {
        word |= mask;
    } else {
        word &= ~mask;
    }
}

RowView RowView::operator^=(ConstRowView rhs) {
    check_same_size(*this, rhs);
    detail::backend_ops(words_.size()).xor_assign(words_, rhs.words_);

    return *this;
}

std::size_t RowView::xor_assign_weight(ConstRowView rhs) {
    check_same_size(*this, rhs);
    return detail::backend_ops(words_.size())
        .xor_assign_weight(words_, rhs.words_);
}

BRow::BRow(std::size_t nbits) : words_(words_for(nbits)), nbits_(nbits) {}

BRow::BRow(BRow&& other) noexcept
    : words_(std::move(other.words_)), nbits_(other.nbits_) {
    other.words_.clear();
    other.nbits_ = 0;
}

BRow& BRow::operator=(BRow&& other) noexcept {
    if (this != &other) {
        words_ = std::move(other.words_);
        nbits_ = other.nbits_;
        other.words_.clear();
        other.nbits_ = 0;
    }
    return *this;
}

BMatrix::BMatrix(std::size_t nrows, std::size_t ncols)
    : words_(matrix_word_count(nrows, ncols)), nrows_(nrows), ncols_(ncols) {}

BMatrix BMatrix::identity(std::size_t n) {
    BMatrix result(n, n);
    for (std::size_t i = 0; i < n; ++i) {
        result.set(i, i, true);
    }
    return result;
}

BMatrix::BMatrix(BMatrix&& other) noexcept
    : words_(std::move(other.words_)), nrows_(other.nrows_),
      ncols_(other.ncols_) {
    other.words_.clear();
    other.nrows_ = 0;
    other.ncols_ = 0;
}

BMatrix& BMatrix::operator=(BMatrix&& other) noexcept {
    if (this != &other) {
        words_ = std::move(other.words_);
        nrows_ = other.nrows_;
        ncols_ = other.ncols_;
        other.words_.clear();
        other.nrows_ = 0;
        other.ncols_ = 0;
    }
    return *this;
}

RowView BMatrix::row(std::size_t i) & {
    check_row_index(i, nrows_);
    auto step = words_for(ncols_);
    auto words = std::span<std::uint64_t>(words_).subspan(i * step, step);
    return {words, ncols_};
}

ConstRowView BMatrix::row(std::size_t i) const& {
    check_row_index(i, nrows_);
    auto step = words_for(ncols_);
    auto words = std::span<const std::uint64_t>(words_).subspan(i * step, step);
    return {words, ncols_};
}

bool BMatrix::get(std::size_t i, std::size_t j) const { return row(i).get(j); }

void BMatrix::set(std::size_t i, std::size_t j, bool bit) {
    row(i).set(j, bit);
}

void BMatrix::xor_rows(std::size_t dst, std::size_t src) {
    auto lhs = row(dst);
    auto rhs = row(src);
    if (dst == src) {
        throw std::invalid_argument("why you xor the same row?");
    }
    lhs ^= rhs;
}

std::size_t BMatrix::weight() const noexcept {
    return detail::backend_ops(words_.size()).weight(words_);
}

RowsView BMatrix::rows(std::size_t first, std::size_t count) & {
    const BMatrix& m = *this;
    return RowsView(*this, m.rows(first, count));
}

ConstRowsView BMatrix::rows(std::size_t first, std::size_t count) const& {
    if (first > nrows_ || count > nrows_ - first) {
        throw std::out_of_range("row range out of bounds");
    }
    return ConstRowsView(*this, first, count);
}

RowsView BMatrix::select(std::span<const std::size_t> ids) & {
    const BMatrix& m = *this;
    return RowsView(*this, m.select(ids));
}

ConstRowsView BMatrix::select(std::span<const std::size_t> ids) const& {
    check_matrix_size(ids.size(), ncols_);
    for (auto i : ids) {
        check_row_index(i, nrows_);
    }
    return ConstRowsView(*this, ids);
}

ConstRowsView::Selection::Selection(std::size_t first,
                                    std::size_t count) noexcept
    : first(first), count(count) {}

ConstRowsView::Selection::Selection(std::span<const std::size_t> indices)
    : ids(std::in_place, indices.begin(), indices.end()) {}

std::size_t ConstRowsView::Selection::size() const noexcept {
    if (ids.has_value()) {
        return ids->size();
    }
    return count;
}

std::size_t ConstRowsView::Selection::source_index(std::size_t i) const {
    check_row_index(i, size());
    if (ids.has_value()) {
        return (*ids)[i];
    }
    return first + i;
}

ConstRowsView::ConstRowsView(const BMatrix& matrix,
                             std::size_t    first,
                             std::size_t    count) noexcept
    : selection_(first, count), matrix_(&matrix) {}

ConstRowsView::ConstRowsView(const BMatrix&               matrix,
                             std::span<const std::size_t> ids)
    : selection_(ids), matrix_(&matrix) {}

std::size_t ConstRowsView::nrows() const noexcept { return selection_.size(); }

ConstRowView ConstRowsView::row(std::size_t i) const {
    return matrix_->row(selection_.source_index(i));
}

std::span<const std::uint64_t> ConstRowsView::window_words() const noexcept {
    const auto step = words_for(ncols());
    const auto words = std::span<const std::uint64_t>(matrix_->words_);
    return words.subspan(selection_.first * step, selection_.count * step);
}

std::size_t ConstRowsView::weight() const noexcept {
    if (!selection_.ids.has_value()) {
        const auto words = window_words();
        return detail::backend_ops(words.size()).weight(words);
    }

    const auto  step = words_for(ncols());
    const auto  words = std::span<const std::uint64_t>(matrix_->words_);
    const auto& ops = detail::backend_ops(step);
    std::size_t total = 0;
    for (auto i : *selection_.ids) {
        total += ops.weight(words.subspan(i * step, step));
    }
    return total;
}

BMatrix ConstRowsView::materialize() const {
    BMatrix res(nrows(), ncols());
    if (res.words_.empty()) {
        return res;
    }

    if (!selection_.ids.has_value()) {
        const auto words = window_words();
        std::copy(words.begin(), words.end(), res.words_.begin());
        return res;
    }

    const auto  step = words_for(ncols());
    const auto  input = std::span<const std::uint64_t>(matrix_->words_);
    auto        output = std::span<std::uint64_t>(res.words_);
    std::size_t i = 0;
    for (auto index : *selection_.ids) {
        const auto source = input.subspan(index * step, step);
        auto       target = output.subspan(i * step, step);
        std::copy(source.begin(), source.end(), target.begin());
        ++i;
    }
    return res;
}

RowsView::RowsView(BMatrix& matrix, ConstRowsView read_only) noexcept
    : read_only_(std::move(read_only)), matrix_(&matrix) {}

RowView RowsView::row(std::size_t i) {
    return matrix_->row(read_only_.selection_.source_index(i));
}

std::size_t ConstColumnView::size() const noexcept { return matrix_->nrows(); }

bool ConstColumnView::get(std::size_t i) const {
    return matrix_->get(i, column_);
}

ConstColumnView BMatrix::column(std::size_t j) const& {
    if (j >= ncols())
        throw std::out_of_range("column index out of range");

    return {*this, j};
}

void RowsView::xor_rows(std::size_t dst, std::size_t src) {
    const auto target = read_only_.selection_.source_index(dst);
    const auto source = read_only_.selection_.source_index(src);
    matrix_->xor_rows(target, source);
}

void BMatrix::swap_rows(std::size_t i, std::size_t j) {
    auto lhs = row(i);
    auto rhs = row(j);
    if (i == j)
        return;

    std::swap_ranges(lhs.words_.begin(), lhs.words_.end(), rhs.words_.begin());
}

BMatrix transpose(const BMatrix& matrix) {
    auto    nrows = matrix.nrows();
    auto    ncols = matrix.ncols();
    BMatrix res(ncols, nrows);

    if (nrows == 0 || ncols == 0)
        return res;

    for (std::size_t i = 0; i < nrows; ++i) {
        auto row = matrix.row(i);
        for (std::size_t j = 0; j < ncols; ++j) {
            if (row.get(j))
                res.set(j, i, true);
        }
    }
    return res;
}

} // namespace bm
