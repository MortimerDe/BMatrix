#include "bm/io.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <istream>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace bm {
namespace {
std::size_t parse_size(const std::string& token) {
    std::size_t size = 0;

    const char* first = token.data();
    const char* last = first + token.size();

    auto result = std::from_chars(first, last, size);

    if (result.ec != std::errc{} || result.ptr != last) {
        throw std::runtime_error("invalid matrix dimension");
    }

    return size;
}

template <class M> void write_text_impl(std::ostream& out, const M& matrix) {
    std::string header = std::to_string(matrix.nrows()) + ' ' +
                         std::to_string(matrix.ncols()) + '\n';

    out.write(header.data(), static_cast<std::streamsize>(header.size()));

    std::string line;

    for (std::size_t row_index = 0; row_index < matrix.nrows() && out;
         ++row_index) {

        const auto row = matrix.row(row_index);

        line.resize(row.size());

        for (std::size_t i = 0; i < row.size(); ++i) {
            if (row.get(i))
                line[i] = '1';
            else
                line[i] = '0';
        }

        out.write(line.data(), static_cast<std::streamsize>(line.size()));
        out.put('\n');
    }

    if (!out) {
        throw std::ios_base::failure(
            "something went wrong while writing the matrix");
    }
}
} // namespace

BMatrix read_text(std::istream& in) {
    std::string line;

    if (!std::getline(in, line)) {
        throw std::runtime_error("where are the matrix dims?");
    }

    std::istringstream header(line);
    header.imbue(std::locale::classic());

    std::string rows_token;
    std::string cols_token;
    std::string extra;

    if (!(header >> rows_token >> cols_token)) {
        throw std::runtime_error("expected two matrix dims");
    }

    if (header >> extra) {
        throw std::runtime_error("expected two matrix dims");
    }

    BMatrix M(parse_size(rows_token), parse_size(cols_token));

    if (M.ncols() == 0)
        return M;

    const auto& locale = std::locale::classic();

    for (std::size_t i = 0; i < M.nrows(); ++i) {
        auto row = M.row(i);

        for (std::size_t j = 0; j < row.size(); ++j) {
            char bit;
            do {
                if (!in.get(bit))
                    throw std::runtime_error("could not read matrix bit");
            } while (std::isspace(bit, locale));

            if (bit != '0' && bit != '1')
                throw std::runtime_error("invalid bit in matrix row " +
                                         std::to_string(i));

            if (bit == '1')
                row.set(j, true);
        }
    }

    return M;
}

void write_text(std::ostream& out, const BMatrix& matrix) {
    write_text_impl(out, matrix);
}
void write_text(std::ostream& out, const RowsView& rows) {
    write_text_impl(out, rows);
}
void write_text(std::ostream& out, const ConstRowsView& rows) {
    write_text_impl(out, rows);
}

namespace {
constexpr std::string_view ver = "BM01";
constexpr std::size_t      dims_bytes = 8;
using BinaryHeader = std::array<char, ver.size() + 2 * dims_bytes>;

void encode_u64(char* bytes, std::uint64_t value) {
    for (std::size_t i = 0; i < dims_bytes; ++i) {
        bytes[i] = static_cast<char>(value & 0xff);
        value >>= 8;
    }
}

std::uint64_t decode_u64(const char* bytes) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < dims_bytes; ++i) {
        const auto byte = static_cast<std::uint8_t>(bytes[i]);
        value |= std::uint64_t{byte} << (8 * i);
    }
    return value;
}

std::streamsize packed_row_size(std::size_t ncols) {
    const auto size = ncols / 8 + (ncols % 8 != 0);
    if (!std::in_range<std::streamsize>(size))
        throw std::length_error("binary matrix row is too large");

    return static_cast<std::streamsize>(size);
}

template <class M> void write_binary_impl(std::ostream& out, const M& matrix) {
    const auto nrows = matrix.nrows();
    const auto ncols = matrix.ncols();

    BinaryHeader header;
    std::copy(ver.begin(), ver.end(), header.begin());

    auto* dims = header.data() + ver.size();
    encode_u64(dims, nrows);
    encode_u64(dims + dims_bytes, ncols);

    if (!out.write(header.data(), header.size()))
        throw std::ios_base::failure("could not write binary matrix header");

    if (nrows == 0 || ncols == 0)
        return;

    const auto                row_size = packed_row_size(ncols);
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(row_size));
    const auto* data = reinterpret_cast<const char*>(bytes.data());

    for (std::size_t i = 0; i < nrows; ++i) {
        const auto row = matrix.row(i);
        std::fill(bytes.begin(), bytes.end(), std::uint8_t{0});

        for (std::size_t j = 0; j < row.size(); ++j) {
            if (row.get(j))
                bytes[j / 8] |= static_cast<std::uint8_t>(1u << (j % 8));
        }

        if (!out.write(data, row_size))
            throw std::ios_base::failure("could not write binary matrix row");
    }
}
} // namespace

BMatrix read_binary(std::istream& in) {
    BinaryHeader header;
    if (!in.read(header.data(), header.size()))
        throw std::runtime_error("incomplete binary matrix header");

    if (std::string_view(header.data(), ver.size()) != ver)
        throw std::runtime_error("invalid binary matrix signature");

    const auto* dims = header.data() + ver.size();
    const auto  nrows = decode_u64(dims);
    const auto  ncols = decode_u64(dims + dims_bytes);

    if (!std::in_range<std::size_t>(nrows) ||
        !std::in_range<std::size_t>(ncols))
        throw std::length_error("binary matrix dims are too large");

    BMatrix matrix(static_cast<std::size_t>(nrows),
                   static_cast<std::size_t>(ncols));

    if (matrix.nrows() == 0 || matrix.ncols() == 0)
        return matrix;

    const auto                row_size = packed_row_size(matrix.ncols());
    const auto                tail_bits = matrix.ncols() % 8;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(row_size));
    auto*                     data = reinterpret_cast<char*>(bytes.data());

    for (std::size_t i = 0; i < matrix.nrows(); ++i) {
        if (!in.read(data, row_size))
            throw std::runtime_error("incomplete binary matrix row");

        if (tail_bits != 0 && (bytes.back() >> tail_bits) != 0)
            throw std::runtime_error("nonzero padding in binary matrix row");

        auto row = matrix.row(i);
        for (std::size_t j = 0; j < row.size(); ++j) {
            if (bytes[j / 8] & (1u << (j % 8)))
                row.set(j, true);
        }
    }

    return matrix;
}

void write_binary(std::ostream& out, const BMatrix& matrix) {
    write_binary_impl(out, matrix);
}

void write_binary(std::ostream& out, const RowsView& rows) {
    write_binary_impl(out, rows);
}

void write_binary(std::ostream& out, const ConstRowsView& rows) {
    write_binary_impl(out, rows);
}

// helpers
namespace {
BMatrix load_file(const std::filesystem::path& path,
                  std::ios::openmode           mode,
                  BMatrix (*read)(std::istream&)) {
    std::ifstream in(path, mode);
    if (!in)
        throw std::ios_base::failure("could not open matrix file for reading");
    return read(in);
}

template <class M>
void save_file(const std::filesystem::path& path,
               const M&                     matrix,
               std::ios::openmode           mode,
               void (*write)(std::ostream&, const M&)) {
    std::ofstream out(path, mode);
    if (!out)
        throw std::ios_base::failure("could not open matrix file for writing");

    write(out, matrix);
    out.close();
    if (!out)
        throw std::ios_base::failure("could not close matrix file");
}
} // namespace

BMatrix load_text(const std::filesystem::path& path) {
    return load_file(path, std::ios::in, read_text);
}

BMatrix load_binary(const std::filesystem::path& path) {
    return load_file(path, std::ios::binary, read_binary);
}

void save_text(const std::filesystem::path& path, const BMatrix& matrix) {
    save_file(path, matrix, std::ios::out, write_text);
}

void save_text(const std::filesystem::path& path, const RowsView& rows) {
    save_file(path, rows, std::ios::out, write_text);
}

void save_text(const std::filesystem::path& path, const ConstRowsView& rows) {
    save_file(path, rows, std::ios::out, write_text);
}

void save_binary(const std::filesystem::path& path, const BMatrix& matrix) {
    save_file(path, matrix, std::ios::binary, write_binary);
}

void save_binary(const std::filesystem::path& path, const RowsView& rows) {
    save_file(path, rows, std::ios::binary, write_binary);
}

void save_binary(const std::filesystem::path& path, const ConstRowsView& rows) {
    save_file(path, rows, std::ios::binary, write_binary);
}

} // namespace bm