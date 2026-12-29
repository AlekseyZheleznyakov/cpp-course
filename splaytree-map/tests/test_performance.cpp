#include <catch2/catch_test_macros.hpp>

#include <string>

#include "splay_tree.hpp"

TEST_CASE("ordered set operations are not quadratic", "[performance]") {
  SplayTree<int> set;

  constexpr int size = 60000;
  for (int value = 0; value < size; ++value) {
    REQUIRE(set.insert(value));
  }

  for (int value = 0; value < size; ++value) {
    REQUIRE(set.contains(value));
    REQUIRE(set.next(value - 1) == value);
  }

  for (int value = 0; value < size; ++value) {
    REQUIRE(set.erase(value));
  }

  REQUIRE(set.empty());
}

TEST_CASE("ordered map operations are not quadratic", "[performance]") {
  SplayTree<int, std::string> map;

  constexpr int size = 60000;
  for (int key = 0; key < size; ++key) {
    REQUIRE(map.insert(key, std::to_string(key)));
  }

  for (int key = 0; key < size; ++key) {
    REQUIRE(map.contains(key));
    REQUIRE(map.find(key) != nullptr);
  }

  for (int key = 0; key < size; ++key) {
    REQUIRE(map.erase(key));
  }

  REQUIRE(map.empty());
}
