#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace bm::scalar {

std::size_t weight(std::span<const std::uint64_t> words) noexcept;

}