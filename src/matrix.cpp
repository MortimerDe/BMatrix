#include "bm/matrix.hpp"
#include "bm/scalar.hpp"

#include <bit>
#include <stdexcept>
#include <utility>

namespace bm {
namespace {

constexpr std::size_t word_bits = 64;

std::size_t words_for(std::size_t nbits) noexcept {
    return nbits / word_bits + (nbits % word_bits != 0);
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
    return scalar::weight(words_);
}

std::size_t ConstRowView::xor_weight(ConstRowView rhs) const {
    check_same_size(*this, rhs);
    std::size_t wt = 0;
    for (std::size_t i = 0; i < words_.size(); ++i) {
        wt += std::popcount(words_[i] ^ rhs.words_[i]);
    }
    return wt;
}

void RowView::set(std::size_t j, bool bit) {
    check_bit_index(j, nbits_);
    auto&      word = words_[j / word_bits];
    const auto mask = std::uint64_t{ 1 } << (j % word_bits);
    if (bit) {
        word |= mask;
    } else {
        word &= ~mask;
    }
}

RowView RowView::operator^=(ConstRowView rhs) {
    check_same_size(*this, rhs);
    for (std::size_t i = 0; i < words_.size(); ++i)
        words_[i] ^= rhs.words_[i];

    return *this;
}

std::size_t RowView::xor_assign_weight(ConstRowView rhs) {
    check_same_size(*this, rhs);
    std::size_t wt = 0;
    for (std::size_t i = 0; i < words_.size(); ++i) {
        words_[i] ^= rhs.words_[i];
        wt += std::popcount(words_[i]);
    }
    return wt;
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

} // namespace bm