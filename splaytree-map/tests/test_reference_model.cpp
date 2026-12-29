#include <catch2/catch_test_macros.hpp>

#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>

#include "splay_tree.hpp"

namespace {

std::optional<int> expected_next(const std::set<int> &reference, int value) {
  const auto it = reference.upper_bound(value);
  if (it == reference.end()) {
    return std::nullopt;
  }
  return *it;
}

std::optional<int> expected_prev(const std::set<int> &reference, int value) {
  auto it = reference.lower_bound(value);
  if (it == reference.begin()) {
    return std::nullopt;
  }

  --it;
  return *it;
}

std::optional<std::pair<int, std::string>>
expected_next(const std::map<int, std::string> &reference, int value) {
  const auto it = reference.upper_bound(value);
  if (it == reference.end()) {
    return std::nullopt;
  }
  return *it;
}

std::optional<std::pair<int, std::string>>
expected_prev(const std::map<int, std::string> &reference, int value) {
  auto it = reference.lower_bound(value);
  if (it == reference.begin()) {
    return std::nullopt;
  }

  --it;
  return *it;
}

} // namespace

TEST_CASE("randomized set operations stay consistent with std::set") {
  std::mt19937 generator(20260513);
  std::uniform_int_distribution<int> operation_distribution(0, 5);
  std::uniform_int_distribution<int> value_distribution(-50, 50);

  SplayTree<int> tree;
  std::set<int> reference;

  for (int step = 0; step < 1000; ++step) {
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
    } else if (operation == 4) {
      REQUIRE(tree.prev(value) == expected_prev(reference, value));
    } else {
      tree.clear();
      reference.clear();
    }

    REQUIRE(tree.size() == reference.size());
    REQUIRE(tree.empty() == reference.empty());
  }
}

TEST_CASE("randomized map operations stay consistent with std::map") {
  std::mt19937 generator(20260514);
  std::uniform_int_distribution<int> operation_distribution(0, 7);
  std::uniform_int_distribution<int> key_distribution(-40, 40);
  std::uniform_int_distribution<int> value_distribution(0, 1000);

  SplayTree<int, std::string> tree;
  std::map<int, std::string> reference;

  for (int step = 0; step < 1000; ++step) {
    const int operation = operation_distribution(generator);
    const int key = key_distribution(generator);
    const std::string value = std::to_string(value_distribution(generator));

    if (operation == 0) {
      REQUIRE(tree.insert(key, value) == reference.insert({key, value}).second);
    } else if (operation == 1) {
      const bool inserted = reference.insert_or_assign(key, value).second;
      REQUIRE(tree.insert_or_assign(key, value) == inserted);
    } else if (operation == 2) {
      REQUIRE(tree.erase(key) == (reference.erase(key) == 1));
    } else if (operation == 3) {
      REQUIRE(tree.contains(key) == reference.contains(key));
      const auto found = reference.find(key);
      if (found == reference.end()) {
        REQUIRE(tree.find(key) == nullptr);
      } else {
        REQUIRE(tree.find(key) != nullptr);
        REQUIRE(*tree.find(key) == found->second);
      }
    } else if (operation == 4) {
      REQUIRE(tree.next(key) == expected_next(reference, key));
    } else if (operation == 5) {
      REQUIRE(tree.prev(key) == expected_prev(reference, key));
    } else if (operation == 6) {
      std::string &actual = tree[key];
      std::string &expected = reference[key];

      REQUIRE(actual == expected);

      actual = value;
      expected = value;
    } else {
      tree.clear();
      reference.clear();
    }

    REQUIRE(tree.size() == reference.size());
    REQUIRE(tree.empty() == reference.empty());
  }
}

TEST_CASE("strings use their natural ordering") {
  SplayTree<std::string> words;
  REQUIRE(words.insert("beta"));
  REQUIRE(words.insert("alpha"));
  REQUIRE(words.insert("gamma"));

  REQUIRE(words.next("beta") == std::optional<std::string>{"gamma"});
  REQUIRE(words.prev("beta") == std::optional<std::string>{"alpha"});

  SplayTree<std::string, int> scores;
  REQUIRE(scores.insert("beta", 2));
  REQUIRE(scores.insert("alpha", 1));
  REQUIRE(scores.insert("gamma", 3));

  REQUIRE(scores.next("beta") ==
          std::optional<std::pair<std::string, int>>{{"gamma", 3}});
  REQUIRE(scores.prev("beta") ==
          std::optional<std::pair<std::string, int>>{{"alpha", 1}});
}
