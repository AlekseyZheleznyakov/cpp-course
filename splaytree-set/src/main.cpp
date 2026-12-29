#include <iostream>
#include <optional>
#include <string>

#include "splay_set.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::cout << std::boolalpha;

    SplaySet root;

    int n;
    std::cin >> n;

    while (n-- > 0) {
        std::string command;
        int value;
        std::cin >> command >> value;

        if (command == "insert")
            root.insert(value);
        else if (command == "delete")
            root.erase(value);
        else if (command == "exists")
            std::cout << root.contains(value) << "\n";
        else if (command == "next") {
            std::optional<int> result = root.next(value);
            if (result)
                std::cout << *result << "\n";
            else
                std::cout << "none\n";
        } else if (command == "prev") {
            std::optional<int> result = root.prev(value);
            if (result)
                std::cout << *result << "\n";
            else
                std::cout << "none\n";
        }
    }

    return 0;
}
