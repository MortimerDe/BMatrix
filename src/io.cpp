#include "bm/io.hpp"

#include <charconv>
#include <istream>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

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
        throw std::runtime_error("where are the matrix dimensions?");
    }

    std::istringstream header(line);
    header.imbue(std::locale::classic());

    std::string rows_token;
    std::string cols_token;
    std::string extra;

    if (!(header >> rows_token >> cols_token)) {
        throw std::runtime_error("expected two matrix dimensions");
    }

    if (header >> extra) {
        throw std::runtime_error("expected two matrix dimensions");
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

} // namespace bm