#include <catch2/catch_test_macros.hpp>

#include <random>
#include <utility>
#include <vector>

#include "cli_test_utils.hpp"

namespace {

void require_cli_output_matches_reference(
    const std::vector<cli_test_utils::Operation>& operations) {
    const auto result = cli_test_utils::run_cli(operations);
    INFO(result.stderr_data);
    REQUIRE(result.exit_code == 0);
    REQUIRE(result.stdout_data == cli_test_utils::expected_output(operations));
}

} // namespace

TEST_CASE("main.cpp handles max-sized random input", "[performance][cli]") {
    std::mt19937 generator(239);
    require_cli_output_matches_reference(
        cli_test_utils::random_test(generator, 100'000, 1'000'000'000));
}

TEST_CASE("main.cpp handles max-sized monotonic input", "[performance][cli]") {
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
            cli_test_utils::monotonic_test(generator, 100'000, delta, window));
    }
}
