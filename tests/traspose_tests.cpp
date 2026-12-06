#include "check.hpp"

#include <bm/matrix.hpp>

int main() {
    bm::BMatrix matrix(65, 130);
    matrix.set(0, 64, true);
    matrix.set(64, 64, true);
    matrix.set(64, 129, true);
    matrix.set(7, 1, true);

    const auto transposed = bm::transpose(matrix);
    check(transposed.nrows() == 130 && transposed.ncols() == 65,
          "transpose dimensions");
    check(transposed.weight() == 4 && transposed.get(64, 0) &&
              transposed.get(64, 64) && transposed.get(129, 64) &&
              transposed.get(1, 7),
          "transpose across word boundaries");

    const auto no_cols = bm::transpose(bm::BMatrix(0, 65));
    check(no_cols.nrows() == 65 && no_cols.ncols() == 0, "transpose zero rows");

    const auto no_rows = bm::transpose(bm::BMatrix(65, 0));
    check(no_rows.nrows() == 0 && no_rows.ncols() == 65,
          "transpose zero columns");

    return report_checks() ? 0 : 1;
}
