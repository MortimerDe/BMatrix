#include <bm/scalar.hpp>

#include <array>
#include <cstdio>
#include <print>

int main() {
    constexpr std::array<std::uint64_t, 8> row{ UINT64_MAX, UINT64_MAX,
                                                UINT64_MAX, UINT64_MAX,
                                                0,          UINT64_MAX,
                                                UINT64_MAX, UINT64_MAX };

    const auto actual = bm::scalar::weight(row);
    if (actual != 448) {
        std::println(stderr, "expected {}, got {}", 448, actual);
        return 1;
    }
    return 0;
}