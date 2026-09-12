#pragma once

#include "bm/matrix.hpp"

#include <iosfwd>

namespace bm {
BMatrix read_text(std::istream& in);

void write_text(std::ostream& out, const BMatrix& matrix);
void write_text(std::ostream& out, const RowsView& rows);
void write_text(std::ostream& out, const ConstRowsView& rows);
} // namespace bm