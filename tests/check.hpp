#pragma once

#include <cstddef>
#include <cstdlib>
#include <print>
#include <source_location>

#include "test_ansi.hpp"

namespace test_detail {

struct Statistics {
    std::size_t passed = 0;
    std::size_t failed = 0;
};

inline Statistics& statistics() noexcept {
    static Statistics stats;
    return stats;
}

} // namespace test_detail

inline bool
check(bool                 condition,
      const char*          message,
      std::source_location location = std::source_location::current()) {
    auto& stats = test_detail::statistics();

    if (condition) {
        ++stats.passed;

        std::println("{}\t+ {}{}{}:{}\t\t{}{}", test_ansi::green,
                     test_ansi::reset, test_ansi::gray, location.file_name(),
                     location.line(), message, test_ansi::reset);
    } else {
        ++stats.failed;

        std::println("{}\t- {}{} {}:{}\t\t{}{}", test_ansi::red,
                     test_ansi::reset, test_ansi::gray, location.file_name(),
                     location.line(), message, test_ansi::reset);
        std::exit(EXIT_FAILURE);
    }

    return condition;
}

inline bool report_checks() {
    const auto& stats = test_detail::statistics();

    const auto total = stats.passed + stats.failed;

    std::println("{}[SUMMARY]{} {} checks: {}{} passed{}, {}{} failed{}",
                 test_ansi::cyan, test_ansi::reset, total, test_ansi::green,
                 stats.passed, test_ansi::reset, test_ansi::red, stats.failed,
                 test_ansi::reset);

    return stats.failed == 0;
}
