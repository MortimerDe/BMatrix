#include "check.hpp"

#include <bm/backend.hpp>
#include <bm/multiply.hpp>

#include <initializer_list>
#include <stdexcept>

namespace {
void test_product() {
    bm::BMatrix lhs(2, 65);
    lhs.set(0, 0, true);
    lhs.set(0, 64, true);
    lhs.set(1, 64, true);

    bm::BMatrix rhs(65, 513);
    rhs.set(0, 1, true);
    rhs.set(0, 512, true);
    rhs.set(64, 1, true);
    rhs.set(64, 63, true);

    const auto product = bm::multiply(lhs, rhs);
    check(product.nrows() == 2 && product.ncols() == 513, "product dimensions");

    check(product.row(0).weight() == 2 && product.get(0, 63) &&
              product.get(0, 512),
          "XOR of two rows");
    check(product.row(1).weight() == 2 && product.get(1, 1) &&
              product.get(1, 63),
          "row selected by bit 64");
}

void test_dimension_mismatch() {
    bool rejected = false;
    try {
        (void)bm::multiply(bm::BMatrix(2, 3), bm::BMatrix(4, 5));
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    check(rejected, "incompatible dimensions");
}
} // namespace

int main() {
    using bm::Backend;

    bm::reset_backend();
    test_product();
    for (auto backend : {Backend::scalar, Backend::avx2, Backend::avx512}) {
        if (bm::set_backend(backend))
            test_product();
    }

    test_dimension_mismatch();
    return report_checks() ? 0 : 1;
}