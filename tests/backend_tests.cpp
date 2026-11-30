#include "check.hpp"

#include <backend_ops.hpp>
#include <bm/backend.hpp>

int main() {
    using bm::Backend;

    const auto automatic = bm::backend();
    const bool has_avx2 = bm::detail::avx2_ops() != nullptr;
    check(bm::backend_available(Backend::avx2) == has_avx2,
          "AVX2 availability through dispatch");

    const bool has_avx512 = bm::detail::avx512_ops() != nullptr;
    check(bm::backend_available(Backend::avx512) == has_avx512,
          "AVX-512 availability through dispatch");

    const auto preferred = has_avx512
                               ? Backend::avx512
                               : (has_avx2 ? Backend::avx2 : Backend::scalar);
    check(automatic == preferred, "automatic backend");

    const auto medium = has_avx2 ? Backend::avx2 : Backend::scalar;
    check(bm::backend_for_words(0) == Backend::scalar, "empty input");
    check(bm::backend_for_words(3) == Backend::scalar, "short input");
    check(bm::backend_for_words(4) == medium, "one AVX2 block");
    check(bm::backend_for_words(7) == medium, "less than an AVX-512 block");
    check(bm::backend_for_words(8) == preferred, "one AVX-512 block");

    check(bm::set_backend(Backend::scalar), "select scalar");
    check(bm::backend() == Backend::scalar, "active scalar backend");

    check(bm::set_backend(Backend::avx2) == has_avx2, "select AVX2");
    check(bm::backend() == (has_avx2 ? Backend::avx2 : Backend::scalar),
          "active backend after selecting AVX2");
    check(bm::backend_for_words(2) == bm::backend(), "manual AVX2 on short input");

    const auto previous = bm::backend();
    check(bm::set_backend(Backend::avx512) == has_avx512, "select AVX-512");
    check(bm::backend() == (has_avx512 ? Backend::avx512 : previous),
          "active backend after selecting AVX-512");
    check(bm::backend_for_words(2) == bm::backend(), "manual AVX-512 on short input");

    bm::reset_backend();
    check(bm::backend() == automatic, "reset automatic backend");
    check(bm::backend_for_words(2) == Backend::scalar, "reset restores short-input policy");
}
