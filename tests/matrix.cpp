#include <bm/io.hpp>
#include <bm/matrix.hpp>

#include <array>
#include <cstdio>
#include <print>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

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
    auto matrix = make_matrix(2, 513, {{0, {0, 63, 512}}, {1, {63, 64}}});

    check(bm::xor_weight(matrix.row(0), matrix.row(1)) == 3, "xor_weight");
    check(matrix.get(0, 63), "xor_weight changed its input");

    check(bm::xor_assign_weight(matrix.row(0), matrix.row(1)) == 3,
          "xor_assign_weight");
    check(matrix.get(0, 0) && !matrix.get(0, 63) && matrix.get(0, 64) &&
              matrix.get(0, 512),
          "xor_assign_weight bits");

    matrix.swap_rows(0, 1);
    check(matrix.get(0, 63) && !matrix.get(0, 512) && !matrix.get(1, 63) &&
              matrix.get(1, 512),
          "swap_rows");

    const std::array<std::size_t, 2> ids{1, 0};
    const auto                       rows = matrix.select(ids);
    check(rows.get(0, 512) && rows.get(1, 63), "select order");
    check(rows.weight() == 5, "select weight");
}

void test_io() {
    std::istringstream input("2 9\n101\n10 0001\t0000 00010\n");
    const auto         matrix = bm::read_text(input);

    constexpr std::string_view text = "2 9\n101100001\n000000010\n";
    std::ostringstream         formatted;
    bm::write_text(formatted, matrix);
    check(formatted.str() == text, "text I/O");

    constexpr char    binary[] = "BM01"
                                 "\x02\0\0\0\0\0\0\0"
                                 "\x09\0\0\0\0\0\0\0"
                                 "\x0d\x01\x80\0";
    std::stringstream packed;
    bm::write_binary(packed, matrix);
    check(packed.str() == std::string_view(binary, sizeof(binary) - 1),
          "BM01 bytes");

    std::ostringstream unpacked;
    bm::write_text(unpacked, bm::read_binary(packed));
    check(unpacked.str() == text, "read_binary");
}
} // namespace

int main() try {
    test_rows();
    test_io();
} catch (const std::exception& error) {
    std::println(stderr, "{}", error.what());
    return 1;
}