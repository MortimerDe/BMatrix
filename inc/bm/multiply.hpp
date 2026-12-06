#pragma once

#include "bm/matrix.hpp"

namespace bm {

BMatrix multiply(const BMatrix& lhs, const BMatrix& rhs);

BRow combine_rows(const BMatrix& matrix, ConstRowView mask);

} // namespace bm
