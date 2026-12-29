#pragma once

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#ifndef SPLAY_SET_CLI_FILENAME
#error "SPLAY_SET_CLI_FILENAME must be provided by the build system."
#endif

namespace cli_test_utils {

enum class CommandType {
    Insert,
    Delete,
    Exists,
    Next,
    Prev,
};

struct Operation {
    CommandType type;
    int value;
};

struct RunResult {
    int exit_code = -1;
    std::string stdout_data;
    std::string stderr_data;
};

inline std::string command_name(CommandType type) {
    switch (type) {
    case CommandType::Insert:
        return "insert";
    case CommandType::Delete:
        return "delete";
    case CommandType::Exists:
        return "exists";
    case CommandType::Next:
        return "next";
    case CommandType::Prev:
        return "prev";
    }

    return "";
}

inline std::vector<Operation> sample_operations() {
    return {
        {CommandType::Insert, 2}, {CommandType::Insert, 5}, {CommandType::Insert, 3},
        {CommandType::Exists, 2}, {CommandType::Exists, 4}, {CommandType::Next, 4},
        {CommandType::Prev, 4},   {CommandType::Delete, 5}, {CommandType::Next, 4},
        {CommandType::Prev, 4},
    };
}

inline std::string format_input(const std::vector<Operation>& operations) {
    std::ostringstream input;
    input << operations.size() << '\n';
    for (const auto& operation : operations) {
        input << command_name(operation.type) << ' ' << operation.value << '\n';
    }
    return input.str();
}

inline std::string expected_output(const std::vector<Operation>& operations) {
    std::set<int> reference;
    std::ostringstream output;

    for (const auto& operation : operations) {
        if (operation.type == CommandType::Insert) {
            reference.insert(operation.value);
        } else if (operation.type == CommandType::Delete) {
            reference.erase(operation.value);
        } else if (operation.type == CommandType::Exists) {
            output << (reference.contains(operation.value) ? "true" : "false") << '\n';
        } else if (operation.type == CommandType::Next) {
            const auto it = reference.upper_bound(operation.value);
            if (it == reference.end()) {
                output << "none\n";
            } else {
                output << *it << '\n';
            }
        } else if (operation.type == CommandType::Prev) {
            auto it = reference.lower_bound(operation.value);
            if (it == reference.begin()) {
                output << "none\n";
            } else {
                --it;
                output << *it << '\n';
            }
        }
    }

    return output.str();
}

inline int random_value(std::mt19937& generator, int bound) {
    std::uniform_int_distribution<int> distribution(-bound, bound);
    return distribution(generator);
}

inline std::vector<Operation> random_test(std::mt19937& generator, int count, int bound) {
    std::set<int> current_values;
    std::vector<Operation> operations;
    operations.reserve(static_cast<std::size_t>(count));

    std::uniform_int_distribution<int> type_distribution(0, 5);
    std::bernoulli_distribution reuse_existing(0.5);

    for (int i = 0; i < count; ++i) {
        const int type = type_distribution(generator);
        int value = random_value(generator, bound);
        if (reuse_existing(generator) && !current_values.empty()) {
            value = *current_values.begin();
        }

        if (type < 2) {
            operations.push_back({CommandType::Insert, value});
            current_values.insert(value);
        } else if (type == 2) {
            operations.push_back({CommandType::Delete, value});
            current_values.erase(value);
        } else if (type == 3) {
            operations.push_back({CommandType::Exists, value});
        } else if (type == 4) {
            operations.push_back({CommandType::Next, value});
        } else {
            operations.push_back({CommandType::Prev, value});
        }
    }

    return operations;
}

inline std::vector<Operation> monotonic_test(std::mt19937& generator, int count, int delta,
                                             int window) {
    std::set<int> current_values;
    std::vector<Operation> operations;
    operations.reserve(static_cast<std::size_t>(count));

    int current = 0;
    int min_value = std::numeric_limits<int>::max();
    int max_value = std::numeric_limits<int>::min();

    std::uniform_int_distribution<int> type_distribution(0, 19);
    std::bernoulli_distribution reuse_existing(0.5);

    for (int i = 0; i < count; ++i) {
        const int type = type_distribution(generator);
        current += delta;

        std::uniform_int_distribution<int> offset_distribution(-window, window);
        int value = current + offset_distribution(generator);
        min_value = std::min(min_value, value);
        max_value = std::max(max_value, value);

        if (type < 5) {
            std::uniform_int_distribution<int> range_distribution(min_value, max_value);
            value = range_distribution(generator);
            if (reuse_existing(generator) && !current_values.empty()) {
                value = *current_values.begin();
            }
        }

        if (type == 0) {
            operations.push_back({CommandType::Delete, value});
            current_values.erase(value);
        } else if (type == 1) {
            operations.push_back({CommandType::Exists, value});
        } else if (type == 2) {
            operations.push_back({CommandType::Next, value});
        } else if (type == 3) {
            operations.push_back({CommandType::Prev, value});
        } else {
            operations.push_back({CommandType::Insert, value});
            current_values.insert(value);
        }
    }

    return operations;
}

inline std::string read_text_file(const std::filesystem::path& path) {
    std::ifstream input(path);
    std::ostringstream content;
    content << input.rdbuf();
    return content.str();
}

inline std::filesystem::path cli_path() {
    return std::filesystem::current_path() / SPLAY_SET_CLI_FILENAME;
}

inline RunResult run_cli(const std::vector<Operation>& operations) {
    static std::uint64_t run_id = 0;
    ++run_id;

    const auto temp_directory = std::filesystem::temp_directory_path();
    const auto unique_stamp = std::to_string(
        static_cast<long long>(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto prefix = "splay_set_cli_" + unique_stamp + "_" + std::to_string(run_id);

    const auto input_path = temp_directory / (prefix + ".in");
    const auto output_path = temp_directory / (prefix + ".out");
    const auto error_path = temp_directory / (prefix + ".err");

    {
        std::ofstream input(input_path);
        input << format_input(operations);
    }

    const std::filesystem::path executable = cli_path();
    const std::string command = "\"" + executable.string() + "\" < \"" + input_path.string() +
                                "\" > \"" + output_path.string() + "\" 2> \"" +
                                error_path.string() + "\"";

    RunResult result;
    result.exit_code = std::system(command.c_str());
    result.stdout_data = read_text_file(output_path);
    result.stderr_data = read_text_file(error_path);

    std::error_code error_code;
    std::filesystem::remove(input_path, error_code);
    std::filesystem::remove(output_path, error_code);
    std::filesystem::remove(error_path, error_code);

    return result;
}

} // namespace cli_test_utils
