#pragma once

#include "bm/matrix.hpp"

namespace bm {

class BMatrix;
class BRow;
class ConstRowView;

BMatrix multiply(const BMatrix& lhs, const BMatrix& rhs);

BRow combine_rows(const BMatrix& matrix, ConstRowView mask);

} // namespace bm
