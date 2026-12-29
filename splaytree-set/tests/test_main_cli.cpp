#include <catch2/catch_test_macros.hpp>

#include <random>
#include <utility>
#include <vector>

#include "cli_test_utils.hpp"

using cli_test_utils::RunResult;

namespace {

void require_cli_output_matches_reference(
    const std::vector<cli_test_utils::Operation>& operations) {
    const RunResult result = cli_test_utils::run_cli(operations);
    INFO(result.stderr_data);
    REQUIRE(result.exit_code == 0);
    REQUIRE(result.stdout_data == cli_test_utils::expected_output(operations));
}

} // namespace

TEST_CASE("main.cpp reproduces the statement sample", "[cli]") {
    require_cli_output_matches_reference(cli_test_utils::sample_operations());
}

TEST_CASE("main.cpp handles randomized tests against std::set", "[cli]") {
    std::mt19937 generator(239);

    for (int i = 0; i < 10; ++i) {
        const int operations_count = (i + 1) * 10;
        CAPTURE(operations_count);
        require_cli_output_matches_reference(
            cli_test_utils::random_test(generator, operations_count, 100));
    }

    for (int i = 0; i < 10; ++i) {
        const int operations_count = (i + 1) * 10;
        CAPTURE(operations_count);
        require_cli_output_matches_reference(
            cli_test_utils::random_test(generator, operations_count, 1'000'000'000));
    }

    const std::vector<int> bounds = {1, 10, 100, 1'000, 10'000};
    for (int bound : bounds) {
        CAPTURE(bound);
        require_cli_output_matches_reference(cli_test_utils::random_test(generator, 2'000, bound));
    }
}

TEST_CASE("main.cpp handles monotonic patterns against std::set", "[cli]") {
    std::mt19937 generator(239);

    const std::vector<std::pair<int, int>> configurations = {
        {1'000, 0},
        {-1'000, 0},
        {100, 1'000},
        {-100, 1'000},
    };

    for (const auto& [delta, window] : configurations) {
        CAPTURE(delta, window);
        require_cli_output_matches_reference(
            cli_test_utils::monotonic_test(generator, 5'000, delta, window));
    }
}
