#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "splay_tree.hpp"

struct Profile {
  int rating = 0;
  std::string note;

  friend bool operator==(const Profile &, const Profile &) = default;
};

struct Metric {
  int value;
  std::string label;

  Metric(int metric_value, std::string metric_label)
      : value(metric_value), label(std::move(metric_label)) {}

  friend bool operator==(const Metric &, const Metric &) = default;
};

struct LessOnlyKey {
  int major;
  int minor;

  friend bool operator<(const LessOnlyKey &lhs, const LessOnlyKey &rhs) {
    if (lhs.major != rhs.major) {
      return lhs.major < rhs.major;
    }
    return lhs.minor < rhs.minor;
  }
};

TEST_CASE("new map starts empty") {
  SplayTree<int, std::string> map;

  REQUIRE(map.empty());
  REQUIRE(map.size() == 0);
  REQUIRE_FALSE(map.contains(10));
  REQUIRE(map.find(10) == nullptr);
  REQUIRE(map.next(10) == std::nullopt);
  REQUIRE(map.prev(10) == std::nullopt);
}

TEST_CASE("map insert, find and duplicate handling") {
  SplayTree<int, std::string> map;

  REQUIRE(map.insert(2, "two"));
  REQUIRE(map.insert(5, "five"));
  REQUIRE_FALSE(map.insert(2, "TWO"));

  REQUIRE(map.size() == 2);
  REQUIRE(map.contains(2));
  REQUIRE(map.contains(5));
  REQUIRE_FALSE(map.contains(3));

  REQUIRE(map.find(2) != nullptr);
  REQUIRE(*map.find(2) == "two");
  REQUIRE(*map.find(5) == "five");
}

TEST_CASE("map insert_or_assign updates existing values") {
  SplayTree<std::string, int> scores;

  REQUIRE(scores.insert_or_assign("alice", 10));
  REQUIRE_FALSE(scores.insert_or_assign("alice", 42));
  REQUIRE(scores.insert_or_assign("bob", 7));

  REQUIRE(scores.size() == 2);
  REQUIRE(scores.find("alice") != nullptr);
  REQUIRE(*scores.find("alice") == 42);
  REQUIRE(*scores.find("bob") == 7);
}

TEST_CASE("map operator square brackets creates default values") {
  SplayTree<std::string, int> counters;

  counters["red"] += 1;
  counters["red"] += 2;
  counters["blue"] = 10;

  REQUIRE(counters.size() == 2);
  REQUIRE(*counters.find("red") == 3);
  REQUIRE(*counters.find("blue") == 10);

  int &red = counters["red"];
  REQUIRE(counters.size() == 2);

  red = 9;
  REQUIRE(*counters.find("red") == 9);

  counters["green"];
  REQUIRE(counters.size() == 3);
  REQUIRE(*counters.find("green") == 0);
}

TEST_CASE("map next and prev return key-value pairs") {
  SplayTree<int, std::string> map;

  REQUIRE(map.insert(10, "ten"));
  REQUIRE(map.insert(30, "thirty"));
  REQUIRE(map.insert(20, "twenty"));

  REQUIRE(map.next(5) ==
          std::optional<std::pair<int, std::string>>{{10, "ten"}});
  REQUIRE(map.next(10) ==
          std::optional<std::pair<int, std::string>>{{20, "twenty"}});
  REQUIRE(map.next(25) ==
          std::optional<std::pair<int, std::string>>{{30, "thirty"}});
  REQUIRE(map.next(30) == std::nullopt);

  REQUIRE(map.prev(35) ==
          std::optional<std::pair<int, std::string>>{{30, "thirty"}});
  REQUIRE(map.prev(30) ==
          std::optional<std::pair<int, std::string>>{{20, "twenty"}});
  REQUIRE(map.prev(15) ==
          std::optional<std::pair<int, std::string>>{{10, "ten"}});
  REQUIRE(map.prev(10) == std::nullopt);
}

TEST_CASE("map erase and clear keep the object reusable") {
  SplayTree<int, std::string> map;

  REQUIRE(map.insert(1, "one"));
  REQUIRE(map.insert(2, "two"));
  REQUIRE(map.insert(3, "three"));

  REQUIRE(map.erase(2));
  REQUIRE_FALSE(map.erase(2));
  REQUIRE_FALSE(map.contains(2));
  REQUIRE(map.size() == 2);

  map.clear();
  REQUIRE(map.empty());
  REQUIRE(map.next(0) == std::nullopt);

  REQUIRE(map.insert(7, "seven"));
  REQUIRE(*map.find(7) == "seven");
}

TEST_CASE("map works with non-primitive value types") {
  SplayTree<std::string, Profile> profiles;

  REQUIRE(profiles.insert("first", Profile{10, "ok"}));
  REQUIRE(profiles.insert_or_assign("second", Profile{20, "good"}));
  REQUIRE_FALSE(profiles.insert_or_assign("first", Profile{99, "updated"}));

  REQUIRE(*profiles.find("first") == Profile{99, "updated"});
  REQUIRE(*profiles.find("second") == Profile{20, "good"});
}

TEST_CASE("map works with different key and value types") {
  SplayTree<char, double> grades;

  REQUIRE(grades.insert('b', 3.5));
  REQUIRE(grades.insert('a', 4.0));
  REQUIRE(grades.insert_or_assign('c', 2.75));

  REQUIRE(grades.next('a') ==
          std::optional<std::pair<char, double>>{{'b', 3.5}});
  REQUIRE(grades.prev('c') ==
          std::optional<std::pair<char, double>>{{'b', 3.5}});
  REQUIRE(*grades.find('a') == 4.0);

  SplayTree<std::string, Metric> metrics;
  REQUIRE(metrics.insert("latency", Metric{120, "ms"}));
  REQUIRE_FALSE(metrics.insert_or_assign("latency", Metric{95, "ms"}));
  REQUIRE(metrics.insert("retries", Metric{3, "count"}));

  REQUIRE(*metrics.find("latency") == Metric{95, "ms"});
  REQUIRE(metrics.next("latency") ==
          std::optional<std::pair<std::string, Metric>>{
              {"retries", Metric{3, "count"}}});
}

TEST_CASE("map accepts compound standard-library key types") {
  using PairKey = std::pair<int, std::string>;

  SplayTree<PairKey, std::string> pair_keys;
  REQUIRE(pair_keys.insert({2, "beta"}, "second"));
  REQUIRE(pair_keys.insert({1, "omega"}, "first"));
  REQUIRE(pair_keys.insert({2, "alpha"}, "middle"));
  REQUIRE_FALSE(pair_keys.insert({2, "alpha"}, "duplicate"));

  REQUIRE(pair_keys.size() == 3);
  REQUIRE(*pair_keys.find({2, "alpha"}) == "middle");
  REQUIRE(
      pair_keys.next({1, "omega"}) ==
      std::optional<std::pair<PairKey, std::string>>{{{2, "alpha"}, "middle"}});
  REQUIRE(
      pair_keys.prev({2, "beta"}) ==
      std::optional<std::pair<PairKey, std::string>>{{{2, "alpha"}, "middle"}});

  using VectorKey = std::vector<int>;

  SplayTree<VectorKey, char> vector_keys;
  REQUIRE(vector_keys.insert({1, 2}, 'a'));
  REQUIRE(vector_keys.insert({1, 2, 0}, 'b'));
  REQUIRE(vector_keys.insert({2}, 'c'));

  REQUIRE(vector_keys.next(VectorKey{1, 2}) ==
          std::optional<std::pair<VectorKey, char>>{{VectorKey{1, 2, 0}, 'b'}});
  REQUIRE(vector_keys.prev(VectorKey{2}) ==
          std::optional<std::pair<VectorKey, char>>{{VectorKey{1, 2, 0}, 'b'}});
}

TEST_CASE("map accepts keys comparable only through operator less") {
  SplayTree<LessOnlyKey, std::string> map;

  REQUIRE(map.insert({2, 0}, "two-zero"));
  REQUIRE(map.insert({1, 5}, "one-five"));
  REQUIRE_FALSE(map.insert({2, 0}, "duplicate"));

  REQUIRE(map.size() == 2);
  REQUIRE(map.contains({1, 5}));
  REQUIRE(map.find({2, 0}) != nullptr);
  REQUIRE(*map.find({2, 0}) == "two-zero");

  const auto next = map.next({1, 5});
  REQUIRE(next.has_value());
  REQUIRE(next->first.major == 2);
  REQUIRE(next->first.minor == 0);
  REQUIRE(next->second == "two-zero");

  const auto prev = map.prev({2, 0});
  REQUIRE(prev.has_value());
  REQUIRE(prev->first.major == 1);
  REQUIRE(prev->first.minor == 5);
  REQUIRE(prev->second == "one-five");
}

TEST_CASE("map const accessors are available") {
  SplayTree<int, std::string> map;
  REQUIRE(map.insert(1, "one"));
  REQUIRE(map.insert(3, "three"));

  const SplayTree<int, std::string> &view = map;

  STATIC_REQUIRE(
      std::is_same_v<
          decltype(std::declval<SplayTree<int, std::string> &>().find(1)),
          std::string *>);
  STATIC_REQUIRE(
      std::is_same_v<
          decltype(std::declval<const SplayTree<int, std::string> &>().find(1)),
          const std::string *>);

  REQUIRE_FALSE(view.empty());
  REQUIRE(view.size() == 2);
  REQUIRE(view.contains(1));

  const std::string *found = view.find(1);
  REQUIRE(found != nullptr);
  REQUIRE(*found == "one");

  REQUIRE(view.next(1) ==
          std::optional<std::pair<int, std::string>>{{3, "three"}});
  REQUIRE(view.prev(3) ==
          std::optional<std::pair<int, std::string>>{{1, "one"}});
}

TEST_CASE("map supports copy and move operations") {
  SplayTree<int, std::string> original;
  REQUIRE(original.insert(1, "one"));
  REQUIRE(original.insert(2, "two"));

  SplayTree<int, std::string> copy(original);
  REQUIRE(copy.size() == 2);
  REQUIRE(*copy.find(1) == "one");
  REQUIRE(*copy.find(2) == "two");

  copy[1] = "changed";
  REQUIRE(*original.find(1) == "one");
  REQUIRE(*copy.find(1) == "changed");

  SplayTree<int, std::string> moved(std::move(copy));
  REQUIRE(moved.size() == 2);
  REQUIRE(*moved.find(1) == "changed");
  REQUIRE(copy.empty());

  SplayTree<int, std::string> assigned;
  REQUIRE(assigned.insert(100, "old"));
  assigned = original;

  REQUIRE(assigned.size() == 2);
  REQUIRE(*assigned.find(1) == "one");
  REQUIRE(*assigned.find(2) == "two");

  assigned[2] = "assigned";
  REQUIRE(*original.find(2) == "two");
  REQUIRE(*assigned.find(2) == "assigned");

  SplayTree<int, std::string> move_assigned;
  REQUIRE(move_assigned.insert(200, "old"));
  move_assigned = std::move(assigned);

  REQUIRE(move_assigned.size() == 2);
  REQUIRE(*move_assigned.find(2) == "assigned");
  REQUIRE(assigned.empty());
}

TEST_CASE("map alias names the two-parameter tree") {
  STATIC_REQUIRE(
      std::is_same_v<SplayMap<int, std::string>, SplayTree<int, std::string>>);
  STATIC_REQUIRE_FALSE(
      std::is_same_v<SplayMap<int, std::string>, SplaySet<int>>);
}
