#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <random>
#include <set>

#include "splay_set.hpp"

namespace {

std::optional<int> expected_next(const std::set<int>& reference, int value) {
    const auto it = reference.upper_bound(value);
    if (it == reference.end()) {
        return std::nullopt;
    }
    return *it;
}

std::optional<int> expected_prev(const std::set<int>& reference, int value) {
    auto it = reference.lower_bound(value);
    if (it == reference.begin()) {
        return std::nullopt;
    }

    --it;
    return *it;
}

void require_same_state(const SplaySet& tree, const std::set<int>& reference) {
    REQUIRE(tree.size() == reference.size());
    REQUIRE(tree.empty() == reference.empty());

    for (int probe = -55; probe <= 55; probe += 5) {
        REQUIRE(tree.contains(probe) == reference.contains(probe));
        REQUIRE(tree.next(probe) == expected_next(reference, probe));
        REQUIRE(tree.prev(probe) == expected_prev(reference, probe));
    }
}

} // namespace

TEST_CASE("randomized operations stay consistent with std::set") {
    std::mt19937 generator(20260419);
    std::uniform_int_distribution<int> operation_distribution(0, 4);
    std::uniform_int_distribution<int> value_distribution(-50, 50);

    SplaySet tree;
    std::set<int> reference;

    for (int step = 0; step < 500; ++step) {
        const int operation = operation_distribution(generator);
        const int value = value_distribution(generator);

        if (operation == 0) {
            REQUIRE(tree.insert(value) == reference.insert(value).second);
        } else if (operation == 1) {
            REQUIRE(tree.erase(value) == (reference.erase(value) == 1));
        } else if (operation == 2) {
            REQUIRE(tree.contains(value) == reference.contains(value));
        } else if (operation == 3) {
            REQUIRE(tree.next(value) == expected_next(reference, value));
        } else {
            REQUIRE(tree.prev(value) == expected_prev(reference, value));
        }

        require_same_state(tree, reference);
    }
}

TEST_CASE("ordered insertions still preserve navigation queries") {
    SplaySet tree;
    std::set<int> reference;

    for (int value = 0; value < 1000; ++value) {
        REQUIRE(tree.insert(value));
        reference.insert(value);
    }

    require_same_state(tree, reference);
}
