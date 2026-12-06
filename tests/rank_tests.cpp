#include "check.hpp"

#include <bm/backend.hpp>
#include <bm/multiply.hpp>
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

void test_nullspace() {
    bm::BMatrix equations(2, 66);
    equations.set(0, 0, true);
    equations.set(0, 1, true);
    equations.set(0, 64, true);
    equations.set(1, 64, true);
    equations.set(1, 65, true);

    bm::RowBasis basis(66);
    check(basis.try_insert(equations.row(1)), "insert pivot 64");
    check(basis.try_insert(equations.row(0)), "insert pivot 0");

    const auto masks = basis.nullspace_basis();
    check(masks.nrows() == 64 && masks.ncols() == 66, "nullspace dimensions");
    check(bm::rank(masks) == masks.nrows(), "independent masks");
    check(bm::multiply(equations, bm::transpose(masks)).weight() == 0,
          "all masks solve all equations");

    const auto free = bm::RowBasis(3).nullspace_basis();
    check(free.nrows() == 3 && free.ncols() == 3 && bm::rank(free) == 3,
          "nullspace with no equations");

    bm::RowBasis full(3);
    const auto   identity = bm::BMatrix::identity(3);
    for (std::size_t i = 0; i < identity.nrows(); ++i)
        (void)full.try_insert(identity.row(i));

    const auto trivial = full.nullspace_basis();
    check(trivial.nrows() == 0 && trivial.ncols() == 3, "full rank nullspace");
}
} // namespace

int main() {
    using bm::Backend;

    check(bm::rank(bm::BMatrix(0, 65)) == 0, "zero rows");
    check(bm::rank(bm::BMatrix(65, 0)) == 0, "zero columns");
    check(bm::rank(bm::BMatrix::identity(65)) == 65, "identity rank");

    bm::reset_backend();
    test_rank();
    test_nullspace();
    for (const auto backend :
         {Backend::scalar, Backend::avx2, Backend::avx512}) {
        if (bm::set_backend(backend))
            test_rank();
    }

    return report_checks() ? 0 : 1;
}
