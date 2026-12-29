#include <catch2/catch_test_macros.hpp>

#include <concepts>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "splay_tree.hpp"

namespace {

struct Ticket {
  int priority;
  std::string code;

  Ticket(int ticket_priority, std::string ticket_code)
      : priority(ticket_priority), code(std::move(ticket_code)) {}

  friend bool operator<(const Ticket &lhs, const Ticket &rhs) {
    if (lhs.priority != rhs.priority) {
      return lhs.priority < rhs.priority;
    }
    return lhs.code < rhs.code;
  }

  friend bool operator==(const Ticket &, const Ticket &) = default;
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

template <class T>
concept HasMapInsert = requires(T tree) { tree.insert(1, 2); };

template <class T>
concept HasSubscript = requires(T tree) { tree[1]; };

} // namespace

TEST_CASE("new set starts empty") {
  SplayTree<int> set;

  REQUIRE(set.empty());
  REQUIRE(set.size() == 0);
  REQUIRE_FALSE(set.contains(0));
  REQUIRE(set.next(0) == std::nullopt);
  REQUIRE(set.prev(0) == std::nullopt);
}

TEST_CASE("set insert rejects duplicates") {
  SplayTree<int> set;

  REQUIRE(set.insert(10));
  REQUIRE_FALSE(set.insert(10));
  REQUIRE(set.insert(5));

  REQUIRE(set.size() == 2);
  REQUIRE(set.contains(10));
  REQUIRE(set.contains(5));
  REQUIRE_FALSE(set.contains(7));
}

TEST_CASE("set next and prev return keys only") {
  SplayTree<int> set;

  REQUIRE(set.insert(10));
  REQUIRE(set.insert(30));
  REQUIRE(set.insert(20));

  REQUIRE(set.next(5) == std::optional<int>{10});
  REQUIRE(set.next(10) == std::optional<int>{20});
  REQUIRE(set.next(25) == std::optional<int>{30});
  REQUIRE(set.next(30) == std::nullopt);

  REQUIRE(set.prev(35) == std::optional<int>{30});
  REQUIRE(set.prev(30) == std::optional<int>{20});
  REQUIRE(set.prev(15) == std::optional<int>{10});
  REQUIRE(set.prev(10) == std::nullopt);
}

TEST_CASE("set erase and clear keep the object reusable") {
  SplayTree<std::string> set;

  REQUIRE(set.insert("red"));
  REQUIRE(set.insert("green"));
  REQUIRE(set.insert("blue"));

  REQUIRE(set.erase("green"));
  REQUIRE_FALSE(set.erase("green"));
  REQUIRE_FALSE(set.contains("green"));
  REQUIRE(set.size() == 2);

  set.clear();
  REQUIRE(set.empty());

  REQUIRE(set.insert("again"));
  REQUIRE(set.contains("again"));
}

TEST_CASE("set works with user-defined ordered keys") {
  SplayTree<Ticket> tickets;

  REQUIRE(tickets.insert(Ticket{20, "backup"}));
  REQUIRE(tickets.insert(Ticket{10, "deploy"}));
  REQUIRE(tickets.insert(Ticket{20, "cleanup"}));
  REQUIRE_FALSE(tickets.insert(Ticket{20, "backup"}));

  REQUIRE(tickets.size() == 3);
  REQUIRE(tickets.contains(Ticket{10, "deploy"}));
  REQUIRE(tickets.next(Ticket{20, "backup"}) ==
          std::optional<Ticket>{Ticket{20, "cleanup"}});
  REQUIRE(tickets.prev(Ticket{20, "cleanup"}) ==
          std::optional<Ticket>{Ticket{20, "backup"}});
}

TEST_CASE("set accepts compound standard-library key types") {
  using PairKey = std::pair<int, std::string>;

  SplayTree<PairKey> pair_keys;
  REQUIRE(pair_keys.insert({2, "beta"}));
  REQUIRE(pair_keys.insert({1, "omega"}));
  REQUIRE(pair_keys.insert({2, "alpha"}));
  REQUIRE_FALSE(pair_keys.insert({2, "alpha"}));

  REQUIRE(pair_keys.size() == 3);
  REQUIRE(pair_keys.contains({1, "omega"}));
  REQUIRE(pair_keys.next({1, "omega"}) == std::optional<PairKey>{{2, "alpha"}});
  REQUIRE(pair_keys.prev({2, "beta"}) == std::optional<PairKey>{{2, "alpha"}});

  using VectorKey = std::vector<int>;

  SplayTree<VectorKey> vector_keys;
  REQUIRE(vector_keys.insert({1, 2}));
  REQUIRE(vector_keys.insert({1, 2, 0}));
  REQUIRE(vector_keys.insert({2}));

  REQUIRE(vector_keys.next(VectorKey{1, 2}) ==
          std::optional<VectorKey>{VectorKey{1, 2, 0}});
  REQUIRE(vector_keys.prev(VectorKey{2}) ==
          std::optional<VectorKey>{VectorKey{1, 2, 0}});
}

TEST_CASE("set accepts keys comparable only through operator less") {
  SplayTree<LessOnlyKey> set;

  REQUIRE(set.insert({2, 0}));
  REQUIRE(set.insert({1, 5}));
  REQUIRE_FALSE(set.insert({2, 0}));

  REQUIRE(set.size() == 2);
  REQUIRE(set.contains({1, 5}));

  const auto next = set.next({1, 5});
  REQUIRE(next.has_value());
  REQUIRE(next->major == 2);
  REQUIRE(next->minor == 0);

  const auto prev = set.prev({2, 0});
  REQUIRE(prev.has_value());
  REQUIRE(prev->major == 1);
  REQUIRE(prev->minor == 5);
}

TEST_CASE("set const accessors are available") {
  SplayTree<int> set;
  REQUIRE(set.insert(1));
  REQUIRE(set.insert(3));

  const SplayTree<int> &view = set;

  STATIC_REQUIRE(
      std::is_same_v<decltype(std::declval<const SplayTree<int> &>().next(1)),
                     std::optional<int>>);
  STATIC_REQUIRE(
      std::is_same_v<decltype(std::declval<const SplayTree<int> &>().prev(3)),
                     std::optional<int>>);

  REQUIRE_FALSE(view.empty());
  REQUIRE(view.size() == 2);
  REQUIRE(view.contains(1));
  REQUIRE(view.next(1) == std::optional<int>{3});
  REQUIRE(view.prev(3) == std::optional<int>{1});
}

TEST_CASE("set specialization exposes set API rather than map API") {
  STATIC_REQUIRE(std::is_same_v<SplayTree<int>, SplayTree<int, void>>);
  STATIC_REQUIRE(std::is_same_v<SplaySet<int>, SplayTree<int>>);
  STATIC_REQUIRE_FALSE(HasMapInsert<SplayTree<int>>);
  STATIC_REQUIRE_FALSE(HasSubscript<SplayTree<int>>);
}

TEST_CASE("set supports copy and move operations") {
  SplayTree<int> original;
  REQUIRE(original.insert(1));
  REQUIRE(original.insert(2));

  SplayTree<int> copy(original);
  REQUIRE(copy.size() == 2);
  REQUIRE(copy.contains(1));
  REQUIRE(copy.contains(2));

  REQUIRE(copy.erase(1));
  REQUIRE(original.contains(1));
  REQUIRE_FALSE(copy.contains(1));

  SplayTree<int> moved(std::move(copy));
  REQUIRE(moved.contains(2));
  REQUIRE(copy.empty());

  SplayTree<int> assigned;
  REQUIRE(assigned.insert(100));
  assigned = original;

  REQUIRE(assigned.size() == 2);
  REQUIRE(assigned.contains(1));
  REQUIRE(assigned.contains(2));

  REQUIRE(assigned.erase(2));
  REQUIRE(original.contains(2));
  REQUIRE_FALSE(assigned.contains(2));

  SplayTree<int> move_assigned;
  REQUIRE(move_assigned.insert(200));
  move_assigned = std::move(assigned);

  REQUIRE(move_assigned.size() == 1);
  REQUIRE(move_assigned.contains(1));
  REQUIRE(assigned.empty());
}
