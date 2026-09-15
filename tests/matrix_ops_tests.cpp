#include "check.hpp"

#include <bm/backend.hpp>
#include <bm/matrix.hpp>

#include <array>
#include <initializer_list>
#include <utility>

namespace {
bm::BMatrix make_matrix(
    std::size_t nrows,
    std::size_t ncols,
    std::initializer_list<
        std::pair<std::size_t, std::initializer_list<std::size_t>>> rows) {
    bm::BMatrix M(nrows, ncols);

    for (const auto& [i, columns] : rows) {
        auto row = M.row(i);

        for (std::size_t j : columns)
            row.set(j, true);
    }

    return M;
}

void test_rows() {
    auto matrix =
        make_matrix(2, 1025, {{0, {0, 63, 1024}}, {1, {63, 64, 512}}});

    check(bm::xor_weight(matrix.row(0), matrix.row(1)) == 4, "xor_weight");
    check(matrix.get(0, 63), "xor_weight changed its input");

    check(bm::xor_assign_weight(matrix.row(0), matrix.row(1)) == 4,
          "xor_assign_weight");
    check(matrix.get(0, 0) && !matrix.get(0, 63) && matrix.get(0, 64) &&
              matrix.get(0, 512) && matrix.get(0, 1024),
          "xor_assign_weight bits");

    matrix.swap_rows(0, 1);
    check(matrix.get(0, 63) && !matrix.get(0, 1024) && !matrix.get(1, 63) &&
              matrix.get(1, 1024),
          "swap_rows");

    const std::array<std::size_t, 2> ids{1, 0};
    const auto                       rows = matrix.select(ids);
    check(rows.get(0, 1024) && rows.get(1, 63), "select order");
    check(rows.weight() == 7, "select weight");

    matrix.xor_rows(0, 1);
    check(matrix.row(0).weight() == 3 && matrix.get(0, 0) &&
              matrix.get(0, 63) && !matrix.get(0, 64) && !matrix.get(0, 512) &&
              matrix.get(0, 1024),
          "xor_rows");
}
} // namespace

int main() {
    using bm::Backend;

    check(bm::set_backend(Backend::scalar), "select scalar for matrix ops");
    test_rows();

    for (auto backend : {Backend::avx2, Backend::avx512}) {
        if (bm::set_backend(backend))
            test_rows();
    }
}
