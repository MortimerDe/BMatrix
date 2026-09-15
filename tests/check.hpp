#pragma once

#include <cstdio>
#include <cstdlib>
#include <print>

inline void check(bool condition, const char* message) {
    if (!condition) {
        std::println(stderr, "{}", message);
        std::exit(EXIT_FAILURE);
    }
}
