# BMatrix

Packed binary matrices over GF(2) in C++23.

## build

Use a C++23 compiler and xmake 3.0.6 or newer.

```sh
xmake
xmake test
```

To use the library from another target in this project, add `add_deps("bm")`.

## read a matrix and get its rank

Text input starts with `rows cols` and a newline. Then come the bits in row order.

```cpp
#include <bm/io.hpp>
#include <bm/rank.hpp>

#include <cstddef>
#include <iostream>
#include <sstream>

int main() {
    std::istringstream in("3 3\n011\n101\n110\n");
    const auto matrix = bm::read_text(in);
    std::cout << bm::rank(matrix) << '\n'; // 2

    bm::RowBasis basis(matrix.ncols());
    for (std::size_t i = 0; i < matrix.nrows(); ++i) {
        if (basis.try_insert(matrix.row(i)))
            std::cout << "rank now " << basis.rank() << '\n';
    }
}
```

Use `RowBasis` when rows arrive one at a time. `try_insert()` returns true
when the new row increases the rank.

## select rows and write them

```cpp
#include <bm/io.hpp>

#include <array>
#include <cstddef>
#include <fstream>

int main() {
    auto matrix = bm::BMatrix::identity(3);
    const std::array<std::size_t, 2> ids{2, 0};
    auto rows = matrix.select(ids);
    rows.xor_rows(1, 0); // matrix row 0 ^= matrix row 2

    std::ofstream out("rows.bm", std::ios::binary);
    bm::write_binary(out, rows);
}
```

The view uses the source matrix's storage. Keep the matrix alive while using
the view, or call `rows.materialize()` for an owned copy. See [io.hpp](inc/bm/io.hpp)
for the `BM01` layout. Open binary files with `std::ios::binary`.

## backends

Auto picks `scalar`, AVX2 or AVX-512 based on CPU support and buffer size.
`backend_for_words(n)` shows the choice for `n` packed 64-bit words.
`set_backend()` sets a library-wide override and returns false if unavailable.
`reset_backend()` goes back to auto.

## benchmarks

```sh
xmake f -m release --benchmarks=y
xmake
xmake run bm_bench --benchmark_repetitions=3
xmake run bm_rank_bench --benchmark_repetitions=3 --benchmark_out="$PWD/rank-results.json"
```
