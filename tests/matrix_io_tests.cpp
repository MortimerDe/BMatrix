#include "check.hpp"

#include <bm/io.hpp>

#include <sstream>
#include <string_view>

int main() {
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
