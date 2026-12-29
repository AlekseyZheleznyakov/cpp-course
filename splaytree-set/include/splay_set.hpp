#pragma once

#include <cstddef>
#include <optional>
#include <set>

struct Node {
    int value;
    Node* left = nullptr;
    Node* right = nullptr;

    Node(int newValue) : value(newValue) {}
};

class SplaySet {
  public:
    SplaySet() : root(nullptr), sizeOfTree(0) {}

    ~SplaySet() { clear(); }

    SplaySet(const SplaySet&) = delete;
    SplaySet& operator=(const SplaySet&) = delete;

    SplaySet(SplaySet&& other) noexcept : root(other.root), sizeOfTree(other.sizeOfTree) {
        other.root = nullptr;
        other.sizeOfTree = 0;
    }

    SplaySet& operator=(SplaySet&& other) noexcept {
        if (this != &other) {
            clear();
            root = other.root;
            sizeOfTree = other.sizeOfTree;
            other.root = nullptr;
            other.sizeOfTree = 0;
        }
        return *this;
    }

    // Insert a value into the set. Returns false for duplicates.
    bool insert(int value);

    // Remove a value from the set. Returns false if the value is absent.
    bool erase(int value);

    // Check whether the value is present in the set.
    [[nodiscard]] bool contains(int value) const noexcept;

    // Return the closest value strictly greater / smaller than the argument.
    [[nodiscard]] std::optional<int> next(int value) const noexcept;
    [[nodiscard]] std::optional<int> prev(int value) const noexcept;

    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    void clear() noexcept;

  private:
    mutable Node* root = nullptr;
    std::size_t sizeOfTree;

    void clearRecursion(Node* node) noexcept;
    void splay(int value) const noexcept;
};
