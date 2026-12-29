#include "splay_set.hpp"

#include <optional>
#include <set>

void SplaySet::clearRecursion(Node* node) noexcept {
    if (!node)
        return;
    clearRecursion(node->left);
    clearRecursion(node->right);
    delete node;
}

void SplaySet::clear() noexcept {
    clearRecursion(root);
    root = nullptr;
    sizeOfTree = 0;
}

void SplaySet::splay(int value) const noexcept {
    if (!root)
        return;

    Node first(0);
    Node* leftMax = &first;
    Node* rightMin = &first;
    Node* current = root;
    first.left = first.right = nullptr;

    while (true) {
        if (value < current->value) {
            if (!current->left)
                break;
            if (value < current->left->value) {
                Node* tmp = current->left;
                current->left = tmp->right;
                tmp->right = current;
                current = tmp;
                if (!current->left)
                    break;
            }
            rightMin->left = current;
            rightMin = current;
            current = current->left;
        } else if (value > current->value) {
            if (!current->right)
                break;
            if (value > current->right->value) {
                Node* tmp = current->right;
                current->right = tmp->left;
                tmp->left = current;
                current = tmp;
                if (!current->right)
                    break;
            }
            leftMax->right = current;
            leftMax = current;
            current = current->right;
        } else
            break;
    }
    leftMax->right = current->left;
    rightMin->left = current->right;
    current->left = first.right;
    current->right = first.left;
    root = current;
}

bool SplaySet::insert(int value) {
    if (!root) {
        root = new Node(value);
        sizeOfTree++;
        return true;
    }
    splay(value);
    if (root->value == value)
        return false;

    Node* newNode = new Node(value);
    if (value < root->value) {
        newNode->left = root->left;
        newNode->right = root;
        root->left = nullptr;
    } else {
        newNode->right = root->right;
        newNode->left = root;
        root->right = nullptr;
    }
    root = newNode;
    sizeOfTree++;
    return true;
}

bool SplaySet::contains(int value) const noexcept {
    if (!root)
        return false;
    splay(value);
    return root->value == value;
}

bool SplaySet::erase(int value) {
    if (!contains(value))
        return false;
    Node* left = root->left;
    Node* right = root->right;
    delete root;
    if (!left)
        root = right;
    else {
        root = left;
        splay(value);
        root->right = right;
    }
    sizeOfTree--;
    return true;
}

std::optional<int> SplaySet::next(int value) const noexcept {
    if (!root)
        return std::nullopt;
    splay(value);
    if (root->value > value)
        return root->value;

    Node* current = root->right;
    if (!current)
        return std::nullopt;
    while (current->left)
        current = current->left;
    return current->value;
}

std::optional<int> SplaySet::prev(int value) const noexcept {
    if (!root)
        return std::nullopt;
    splay(value);
    if (root->value < value)
        return root->value;

    Node* current = root->left;
    if (!current)
        return std::nullopt;
    while (current->right)
        current = current->right;
    return current->value;
}

std::size_t SplaySet::size() const noexcept {
    return sizeOfTree;
}

bool SplaySet::empty() const noexcept {
    return sizeOfTree == 0;
}
