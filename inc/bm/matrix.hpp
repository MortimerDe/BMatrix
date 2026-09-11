#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace bm {

class BMatrix;
class RowView;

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

    ConstRowView(std::span<const std::uint64_t> words,
                 std::size_t                    nbits) noexcept
        : words_(words), nbits_(nbits) {}

    std::span<const std::uint64_t> words_;
    std::size_t                    nbits_;
};

class RowView {
public:
    operator ConstRowView() const noexcept { return { words_, nbits_ }; }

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

class BRow {
public:
    explicit BRow(std::size_t nbits);

    BRow(const BRow&) = default;
    BRow& operator=(const BRow&) = default;
    BRow(BRow&& other) noexcept;
    BRow& operator=(BRow&& other) noexcept;

    RowView      view() & noexcept { return { words_, nbits_ }; }
    ConstRowView view() const& noexcept { return { words_, nbits_ }; }
    ConstRowView view() const&& = delete;

    // maybe NOT?
    // operator RowView() & noexcept { return view(); }
    // operator ConstRowView() const& noexcept { return view(); }
    // operator ConstRowView() const&& = delete;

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

inline std::size_t xor_weight(ConstRowView lhs, ConstRowView rhs) {
    return lhs.xor_weight(rhs);
}

inline std::size_t xor_assign_weight(RowView lhs, ConstRowView rhs) {
    return lhs.xor_assign_weight(rhs);
}

} // namespace bm