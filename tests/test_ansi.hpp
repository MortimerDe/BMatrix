#pragma once

namespace test_ansi {
inline constexpr char reset[] = "\033[0m";
inline constexpr char red[] = "\033[31m";
inline constexpr char green[] = "\033[32m";
inline constexpr char yellow[] = "\033[33m";
inline constexpr char cyan[] = "\033[36m";
inline constexpr char gray[] = "\033[38;2;64;64;64m";
} // namespace test_ansi