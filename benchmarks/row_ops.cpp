#include <benchmark/benchmark.h>
#include <bm/backend.hpp>
#include <bm/matrix.hpp>

#include <cstdint>
#include <random>
#include <string>
#include <utility>

namespace {
bm::BRow make_row(std::size_t bits, std::uint64_t seed) {
    std::mt19937_64 rng(seed);
    bm::BRow        row(bits);
    for (std::size_t i = 0; i < bits; ++i)
        row.set(i, (rng() & 1) != 0);
    return row;
}

void weight(benchmark::State& state, bm::Backend backend) {
    if (!bm::set_backend(backend)) {
        state.SkipWithError("backend unavailable");
        return;
    }

    const auto row = make_row(static_cast<std::size_t>(state.range(0)), 1);
    const auto view = row.view();
    for ([[maybe_unused]] auto iteration : state) {
        auto result = view.weight();
        benchmark::DoNotOptimize(result);
    }
}

void xor_assign_weight(benchmark::State& state, bm::Backend backend) {
    if (!bm::set_backend(backend)) {
        state.SkipWithError("backend unavailable");
        return;
    }

    const auto bits = static_cast<std::size_t>(state.range(0));
    auto       lhs = make_row(bits, 1);
    const auto rhs = make_row(bits, 2);
    auto       dst = lhs.view();
    const auto src = rhs.view();
    benchmark::DoNotOptimize(dst);

    for ([[maybe_unused]] auto iteration : state) {
        auto result = dst.xor_assign_weight(src);
        benchmark::DoNotOptimize(result);
        benchmark::ClobberMemory();
    }
}
} // namespace

int main(int argc, char** argv) {
    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv))
        return 1;

    constexpr std::pair<bm::Backend, const char*> backends[] = {
        {bm::Backend::scalar, "scalar"},
        {bm::Backend::avx2, "avx2"},
        {bm::Backend::avx512, "avx512"},
    };

    for (const auto& [backend, name] : backends) {
        if (!bm::backend_available(backend))
            continue;

        const auto weight_name = std::string("weight/") + name;
        const auto xor_name = std::string("xor_assign_weight/") + name;
        benchmark::RegisterBenchmark(weight_name.c_str(), weight, backend)
            ->Arg(65)
            ->Arg(513)
            ->Arg(8193);
        benchmark::RegisterBenchmark(xor_name.c_str(), xor_assign_weight,
                                     backend)
            ->Arg(65)
            ->Arg(513)
            ->Arg(8193);
    }

    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
}