#include "check.hpp"

#include <bm/backend.hpp>
#include <bm/rank.hpp>

#include <array>
#include <stdexcept>

namespace {
void test_rank() {
    bm::BMatrix matrix(6, 1025);
    matrix.set(0, 64, true);
    matrix.set(0, 65, true);
    matrix.set(0, 512, true);
    matrix.set(1, 63, true);
    matrix.set(1, 64, true);
    matrix.set(1, 1024, true);
    matrix.set(2, 65, true);
    matrix.set(2, 1024, true);

    matrix.set(3, 64, true);
    matrix.set(3, 512, true);
    matrix.set(3, 1024, true);
    matrix.set(5, 0, true);
    matrix.set(5, 1024, true);

    bm::RowBasis         basis(matrix.ncols());
    constexpr std::array added{true, true, true, false, false, true};
    constexpr std::array<std::size_t, 6> ranks{1, 2, 3, 3, 3, 4};
    for (std::size_t i = 0; i < added.size(); ++i) {
        check(basis.try_insert(matrix.row(i)) == added[i], "row independence");
        check(basis.rank() == ranks[i], "rank after insertion");
    }

    const std::array<std::size_t, 4> ids{3, 0, 3, 2};
    const auto&                      read_only = matrix;
    check(bm::rank(matrix) == 4, "matrix rank");
    check(bm::rank(read_only.rows(0, 4)) == 3, "rank of a row range");
    check(bm::rank(read_only.select(ids)) == 2, "rank of a const selection");
    check(bm::rank(matrix.select(ids)) == 2, "rank of a mutable selection");

    bm::BRow wrong_width(1026);
    bool     rejected = false;
    try {
        (void)basis.try_insert(wrong_width.view());
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    check(rejected && basis.rank() == 4, "width mismatch preserves rank");
}
} // namespace

int main() {
    using bm::Backend;

    check(bm::rank(bm::BMatrix(0, 65)) == 0, "zero rows");
    check(bm::rank(bm::BMatrix(65, 0)) == 0, "zero columns");
    check(bm::rank(bm::BMatrix::identity(65)) == 65, "identity rank");

    bm::reset_backend();
    test_rank();
    for (const auto backend :
         {Backend::scalar, Backend::avx2, Backend::avx512}) {
        if (bm::set_backend(backend))
            test_rank();
    }

    return report_checks() ? 0 : 1;
}