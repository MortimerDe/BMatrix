#include <benchmark/benchmark.h>
#include <bm/backend.hpp>
#include <bm/rank.hpp>

#include <optional>
#include <random>
#include <string>
#include <utility>

namespace {
using Backend = std::optional<bm::Backend>;

bool select_backend(benchmark::State& state, Backend backend) {
    if (!backend) {
        bm::reset_backend();
        return true;
    }

    if (bm::set_backend(*backend))
        return true;

    state.SkipWithError("backend unavailable");
    return false;
}

bm::BMatrix make_matrix(const benchmark::State& state) {
    std::mt19937_64 rng(7);
    bm::BMatrix     matrix(static_cast<std::size_t>(state.range(0)),
                           static_cast<std::size_t>(state.range(1)));
    for (std::size_t i = 0; i < matrix.nrows(); ++i) {
        auto row = matrix.row(i);
        for (std::size_t j = 0; j < row.size(); ++j)
            row.set(j, (rng() & 1) != 0);
    }
    return matrix;
}

void batch_rank(benchmark::State& state, Backend backend) {
    if (!select_backend(state, backend))
        return;

    const auto matrix = make_matrix(state);
    for ([[maybe_unused]] auto iteration : state) {
        auto result = bm::rank(matrix);
        benchmark::DoNotOptimize(result);
    }
}

void insert_dependent(benchmark::State& state, Backend backend) {
    if (!select_backend(state, backend))
        return;

    const auto   matrix = make_matrix(state);
    bm::RowBasis basis(matrix.ncols());
    bm::BRow     dependent(matrix.ncols());
    for (std::size_t i = 0; i < matrix.nrows(); ++i) {
        const auto row = matrix.row(i);
        (void)basis.try_insert(row);
        if (i % 2 == 0)
            dependent ^= row;
    }

    const auto row = dependent.view();
    if (basis.try_insert(row)) {
        state.SkipWithError("expected a dependent row");
        return;
    }

    for ([[maybe_unused]] auto iteration : state) {
        auto inserted = basis.try_insert(row);
        benchmark::DoNotOptimize(inserted);
    }
}

void register_cases(const char* name, Backend backend) {
    for (const auto& [operation, run] :
         {std::pair{"rank", batch_rank},
          std::pair{"insert_dependent", insert_dependent}}) {
        const auto label = std::string(operation) + '/' + name;
        benchmark::RegisterBenchmark(label.c_str(), run, backend)
            ->Args({32, 129})
            ->Args({128, 513})
            ->Args({256, 2049});
    }
}
} // namespace

int main(int argc, char** argv) {
    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv))
        return 1;

    register_cases("auto", std::nullopt);
    const std::pair<bm::Backend, const char*> backends[] = {
        {bm::Backend::scalar, "scalar"},
        {bm::Backend::avx2, "avx2"},
        {bm::Backend::avx512, "avx512"},
    };
    for (const auto& [backend, name] : backends) {
        if (bm::backend_available(backend))
            register_cases(name, backend);
    }

    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
}