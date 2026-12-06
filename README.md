# BMatrix

BMatrix is a C++23 library for packed binary matrices over GF(2). It supports
row views, XOR and bit counting, batch and incremental rank, and file I/O
in text and binary `BM01` formats.

## Tech

- **xmake** for builds and tests.
- **Scalar, AVX2, and AVX-512** backends. Auto mode picks one based on CPU
  support and the size of the input.
- **Google Benchmark** for optional performance tests.

## Build

You need xmake 3.0.6 or newer and a C++23 toolchain. The tests use `<print>`.

From the project root, build the static library and run the tests.

```sh
xmake f -m release --benchmarks=n
xmake build bm
xmake test
```

Use `-m debug` for a debug build. Public headers are in `include/bm/`.
To link from another target in the same project, use `add_deps("bm")`.

## Use with xmake

From the root of your application repository, add BMatrix as a submodule
and check out `v0.1.0`.

```sh
git submodule add https://github.com/MortimerDe/BMatrix.git vendor/BMatrix
git -C vendor/BMatrix switch --detach v0.1.0
```

In your application's `xmake.lua`, include the submodule and add `bm`
as a target dependency.

```lua
set_languages("c++23")
includes("vendor/BMatrix")

target("app")
    set_kind("binary")
    add_files("main.cpp")
    add_deps("bm")
```

Include `<bm/matrix.hpp>` in your code and run `xmake build app`.
xmake builds BMatrix and links it into your application.

Commit the build settings and the submodule entry to pin the BMatrix version.

```sh
git add .gitmodules vendor/BMatrix xmake.lua
git commit -m "Pin BMatrix v0.1.0"
```

Clone the application with `git clone --recurse-submodules`. In an existing
checkout, run `git submodule update --init --recursive` to fetch the pinned
version.


## Matrices and views

Include `<bm/matrix.hpp>`. `BMatrix(rows, cols)` starts with all bits set to zero.
Row and column indices start at zero.

```cpp
bm::BMatrix matrix(3, 5);
matrix.set(0, 1, true);
matrix.set(1, 2, true);
matrix.set(2, 3, true);

auto row = matrix.row(0);
auto range = matrix.rows(0, 2); // first two rows

const std::array<std::size_t, 2> ids{2, 0};
auto selected = matrix.select(ids);
auto copy = selected.materialize();
```

`select()` keeps the order and any duplicates in `ids`. Views borrow the
matrix's storage, so keep it valid while you use them. `materialize()` makes
an owning copy. Use `BRow` for a standalone row that owns its data.

## Row operations

Mutable views write through to the matrix. `weight()` counts set bits in
a row, a selection, or the whole matrix.

```cpp
auto dst = matrix.row(0);
const auto src = matrix.row(1);

const auto distance = bm::xor_weight(dst, src); // Hamming distance
const auto new_weight = bm::xor_assign_weight(dst, src); // updates dist
```

For plain XOR, use `dst ^= src` or `matrix.xor_rows(dst_index, src_index)`.
Use `matrix.swap_rows(i, j)` to exchange two rows.

Indices passed to a selection are local to that selection.

```cpp
selected.xor_rows(1, 0); // matrix row 0 ^= matrix row 2
```

The two indices passed to `xor_rows()` must refer to different source rows.

## Column views

`column(j)` gives a read-only view of column `j`. It has one bit per row
and reflects changes to the matrix.

```cpp
bm::BMatrix matrix(2, 3);
const auto column = matrix.column(1);

matrix.set(0, 1, true);
const bool first = column.get(0); // true
```

Keep the matrix alive while using the view. Take a new view after moving
or replacing the matrix.

## Transpose, multiplication and row combinations

`transpose(H)` copies an `m × n` matrix into an `n × m` matrix.

`multiply(A, B)` computes the matrix product over GF(2) and requires
`A.ncols() == B.nrows()`.

`combine_rows(H, mask)` XORs the rows selected by the set bits of `mask`.
The mask has `H.nrows()` bits and the result has `H.ncols()` bits.
Both `multiply` and `combine_rows` are declared in `<bm/multiply.hpp>`.

```cpp
bm::BMatrix H(2, 3);
H.set(0, 0, true);
H.set(0, 1, true);
H.set(1, 0, true);
H.set(1, 2, true);

const auto Ht = bm::transpose(H);
const auto product = bm::multiply(H, Ht); // 2 × 2

bm::BRow mask(H.nrows());
mask.set(0, true);
mask.set(1, true);
const auto combined = bm::combine_rows(H, mask.view()); // [0, 1, 1]
```

## Rank

Include `<bm/rank.hpp>`. `bm::rank()` works on a matrix or a row selection.

```cpp
const auto rank = bm::rank(matrix);
```

Use `bm::RowBasis` to keep the rank as you add rows. All rows must have the
same width. `try_insert()` returns `true` when the row increases the rank.

This collects a set of independent rows by index.

```cpp
bm::RowBasis basis(matrix.ncols());
std::vector<std::size_t> independent_rows;

for (std::size_t i = 0; i < matrix.nrows(); ++i) {
    if (basis.try_insert(matrix.row(i)))
        independent_rows.push_back(i);
}
```

`basis.rank()` gives the rank at any point, including between insertions.

### Null space

`RowBasis::nullspace_basis()` returns a basis for the solutions of the
homogeneous system represented by the inserted rows. For equations of
width `n` and rank `r`, the result has `n - r` rows of `n` bits each.

For the matrix above, insert `Ht.row(0)` to keep column `0` at zero.
Each returned mask can then be used to combine rows of `H`.

```cpp
bm::RowBasis equations(H.nrows());
(void)equations.try_insert(Ht.row(0));

const auto masks = equations.nullspace_basis();
for (std::size_t i = 0; i < masks.nrows(); ++i) {
    const auto row = bm::combine_rows(H, masks.row(i));
    // row.get(0) is false
}
```

### Row-space coordinates

Build a `RowSpaceSolver` once to look up several targets against the same
matrix.

`coordinates(target)` takes a row of `H.ncols()` bits and returns
one mask of `H.nrows()` bits that reconstructs `target` through
`combine_rows`. A target outside the row space gives `std::nullopt`.

```cpp
const bm::RowSpaceSolver solver(H);
const auto coordinates = solver.coordinates(combined.view());

bm::BRow outside(H.ncols());
outside.set(0, true);
const auto missing = solver.coordinates(outside.view()); // std::nullopt
```

## File I/O

Include `<bm/io.hpp>`. The file helpers take a path and open the file
in the right mode.

| Format | Load | Save |
| --- | --- | --- |
| Text | `bm::load_text(path)` | `bm::save_text(path, matrix)` |
| Binary (`BM01`) | `bm::load_binary(path)` | `bm::save_binary(path, matrix)` |

This saves a text matrix in binary form.

```cpp
const auto from_text = bm::load_text("matrix.txt");
bm::save_binary("matrix.bm", from_text);
```

Text files start with `rows cols` on their own line. The bits follow
in row order, with spaces or line breaks wherever you need them.

Both save functions also accept row selections.

## Backends

Include `<bm/backend.hpp>`. `bm::backend()` shows the current preference,
and `bm::backend_for_words(n)` shows the choice for a buffer of `n`
packed 64-bit words. Auto mode uses `scalar` for short buffers.

`bm::set_backend()` forces a backend for the whole library and returns
`false` if it is unavailable. `bm::reset_backend()` goes back to auto.

## Benchmarks

`bm_bench` measures row operations. `bm_rank_bench` measures rank and
insertion of a dependent row into an existing basis.

```sh
xmake f -m release --benchmarks=y
xmake
xmake run bm_bench --benchmark_repetitions=3
xmake run bm_rank_bench --benchmark_repetitions=3 --benchmark_out="$PWD/rank-results.json"
```
