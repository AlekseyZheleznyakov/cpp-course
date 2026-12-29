#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <random>
#include <set>

#include "splay_set.hpp"

namespace {

std::set<int> make_random_values(int count) {
    std::mt19937 generator(20260419 + count);
    std::uniform_int_distribution<int> distribution(-1'000'000'000, 1'000'000'000);

    std::set<int> values;
    while (static_cast<int>(values.size()) < count) {
        values.insert(distribution(generator));
    }

    return values;
}

} // namespace

TEST_CASE("ordered insertions stay practical on large inputs", "[performance]") {
    const int count = GENERATE(1'000, 10'000, 200'000);
    CAPTURE(count);

    SplaySet tree;
    for (int value = 0; value < count; ++value) {
        REQUIRE(tree.insert(value));
    }

    REQUIRE(tree.size() == static_cast<std::size_t>(count));
}

TEST_CASE("random insertions and lookups match the reference model on large inputs",
          "[performance]") {
    const int count = GENERATE(1'000, 10'000, 200'000);
    CAPTURE(count);

    const std::set<int> reference = make_random_values(count);
    SplaySet tree;

    for (int value : reference) {
        REQUIRE(tree.insert(value));
    }

    for (int value : reference) {
        REQUIRE(tree.contains(value));
    }

    REQUIRE(tree.size() == reference.size());
}

TEST_CASE("random insertions followed by removals leave the tree empty", "[performance]") {
    const int count = GENERATE(1'000, 10'000, 200'000);
    CAPTURE(count);

    const std::set<int> reference = make_random_values(count);
    SplaySet tree;

    for (int value : reference) {
        REQUIRE(tree.insert(value));
    }

    for (int value : reference) {
        REQUIRE(tree.erase(value));
    }

    REQUIRE(tree.empty());
    REQUIRE(tree.size() == 0);
}
