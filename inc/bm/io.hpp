#pragma once

#include "bm/matrix.hpp"

#include <filesystem>
#include <iosfwd>

namespace bm {
// "rows cols" on the first line, then bits in row order
// whitespace between bits is fine
BMatrix read_text(std::istream& in);

// "BM01", then rows and cols (uint64_t, little-endian)
// each row starts on a new byte. column 0 is bit 0 of that byte
// padding in the last byte is zero
BMatrix read_binary(std::istream& in);

void write_text(std::ostream& out, const BMatrix& matrix);
void write_text(std::ostream& out, const RowsView& rows);
void write_text(std::ostream& out, const ConstRowsView& rows);

void write_binary(std::ostream& out, const BMatrix& matrix);
void write_binary(std::ostream& out, const RowsView& rows);
void write_binary(std::ostream& out, const ConstRowsView& rows);

// helpers
BMatrix load_text(const std::filesystem::path& path);
BMatrix load_binary(const std::filesystem::path& path);

void save_text(const std::filesystem::path& path, const BMatrix& matrix);
void save_text(const std::filesystem::path& path, const RowsView& rows);
void save_text(const std::filesystem::path& path, const ConstRowsView& rows);

void save_binary(const std::filesystem::path& path, const BMatrix& matrix);
void save_binary(const std::filesystem::path& path, const RowsView& rows);
void save_binary(const std::filesystem::path& path, const ConstRowsView& rows);
} // namespace bm