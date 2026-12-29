#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <utility>

#include "splay_set.hpp"

TEST_CASE("new set starts empty") {
    SplaySet set;

    REQUIRE(set.empty());
    REQUIRE(set.size() == 0);
    REQUIRE_FALSE(set.contains(0));
    REQUIRE(set.next(0) == std::nullopt);
    REQUIRE(set.prev(0) == std::nullopt);
}

TEST_CASE("insert and contains") {
    SplaySet s;

    REQUIRE(s.insert(10));
    REQUIRE(s.contains(10));
    REQUIRE_FALSE(s.insert(10));
    REQUIRE(s.size() == 1);
    REQUIRE_FALSE(s.empty());

    REQUIRE(s.next(9) == std::optional<int>{10});
    REQUIRE(s.prev(11) == std::optional<int>{10});
}

TEST_CASE("insert and contains multiple") {
    SplaySet s;

    for (int i = 1; i <= 10; i++) {
        REQUIRE(s.insert(i * 2));
        REQUIRE(s.contains(i * 2));
        REQUIRE_FALSE(s.contains(i * 2 - 1));
    }

    // extra ordering checks (colleague idea)
    REQUIRE(s.next(0) == std::optional<int>{2});
    REQUIRE(s.prev(21) == std::optional<int>{20});

    for (int i = 1; i <= 10; i++) {
        REQUIRE(s.contains(i * 2));
        REQUIRE_FALSE(s.contains(i * 2 - 1));
    }
}

TEST_CASE("erase") {
    SplaySet s;
    s.insert(5);

    REQUIRE(s.erase(5));
    REQUIRE_FALSE(s.contains(5));
    REQUIRE_FALSE(s.erase(5));

    REQUIRE(s.next(4) == std::nullopt);
    REQUIRE(s.prev(6) == std::nullopt);
}

TEST_CASE("insert and erase multiple") {
    SplaySet s;

    for (int i = 1; i <= 12; i++) {
        s.insert(i * 2);
    }

    REQUIRE(s.next(0) == std::optional<int>{2});
    REQUIRE(s.prev(100) == std::optional<int>{24});

    for (int i = 1; i <= 12; i++) {
        REQUIRE(s.erase(i * 2));
        REQUIRE_FALSE(s.contains(i * 2));
    }

    REQUIRE(s.next(0) == std::nullopt);
    REQUIRE(s.prev(100) == std::nullopt);
}

TEST_CASE("insert rejects duplicates and erase rejects absent values") {
    SplaySet set;

    REQUIRE(set.insert(10));
    REQUIRE_FALSE(set.insert(10));
    REQUIRE(set.size() == 1);

    REQUIRE_FALSE(set.erase(5));
    REQUIRE(set.erase(10));
    REQUIRE_FALSE(set.erase(10));
    REQUIRE(set.empty());
}

TEST_CASE("next and prev respect strict ordering") {
    SplaySet set;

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

TEST_CASE("empty after clear") {
    SplaySet s;
    s.insert(2);

    s.clear();

    REQUIRE(s.empty());
    REQUIRE(s.size() == 0);

    REQUIRE(s.next(0) == std::nullopt);
    REQUIRE(s.prev(0) == std::nullopt);
}

TEST_CASE("clear twice and reuse") {
    SplaySet s;

    for (int i = 1; i <= 5; i++) {
        s.insert(i * i);
    }

    s.clear();
    REQUIRE(s.empty());

    for (int i = 1; i <= 5; i++) {
        s.insert(i * i - 1);
    }

    REQUIRE(s.next(0) == std::optional<int>{3});
    s.clear();

    REQUIRE(s.empty());
}

TEST_CASE("clear removes all elements and keeps the object reusable") {
    SplaySet set;

    REQUIRE(set.insert(1));
    REQUIRE(set.insert(2));
    REQUIRE(set.insert(3));

    set.clear();

    REQUIRE(set.empty());
    REQUIRE(set.size() == 0);
    REQUIRE_FALSE(set.contains(2));
    REQUIRE(set.next(2) == std::nullopt);
    REQUIRE(set.prev(2) == std::nullopt);

    REQUIRE(set.insert(7));
    REQUIRE(set.contains(7));
}

TEST_CASE("move constructor") {
    SplaySet s1;
    s1.insert(10);
    s1.insert(42);

    SplaySet s2(std::move(s1));

    REQUIRE(s2.size() == 2);
    REQUIRE(s2.contains(10));
    REQUIRE(s2.contains(42));

    REQUIRE(s2.next(10) == std::optional<int>{42});
}

TEST_CASE("move assignment") {
    SplaySet s2;
    s2.insert(100);

    {
        SplaySet s1;
        s1.insert(10);
        s1.insert(42);

        s2 = std::move(s1);
    }

    REQUIRE(s2.size() == 2);
    REQUIRE_FALSE(s2.contains(100));
    REQUIRE(s2.contains(10));
    REQUIRE(s2.contains(42));
}

TEST_CASE("next and prev strict ordering") {
    SplaySet set;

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
