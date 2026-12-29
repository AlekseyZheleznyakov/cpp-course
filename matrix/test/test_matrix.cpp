#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>

#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Matrix.h"

namespace {

template <class Exception, class Callable> void expect_throw(Callable&& callable) {
    bool exception_was_thrown = false;

    try {
        std::forward<Callable>(callable)();
    } catch (const Exception&) {
        exception_was_thrown = true;
    }

    assert(exception_was_thrown);
}

void test_creation_and_basic_properties() {
    Matrix empty;
    assert(empty.rows() == 0);
    assert(empty.cols() == 0);
    assert(empty.empty());

    Matrix matrix(2, 3, 1.5f);
    assert(matrix.rows() == 2);
    assert(matrix.cols() == 3);
    assert(!matrix.empty());
    assert(std::fabs(matrix[{0, 0}] - 1.5f) <= Matrix::epsilon());
    assert(std::fabs(matrix[{1, 2}] - 1.5f) <= Matrix::epsilon());
}

void test_initializer_list_copy_and_assignment() {
    Matrix original{{1.0f, 2.0f}, {3.0f, 4.0f}};
    Matrix copy(original);
    Matrix assigned;
    assigned = original;

    assert(copy == original);
    assert(assigned == original);
}

void test_bad_initializer_list_throws() {
    expect_throw<std::invalid_argument>([] {
        const Matrix invalid{{1.0f, 2.0f}, {3.0f}};
        (void)invalid;
    });
}

void test_stream_input_and_output() {
    std::stringstream input("2 2\n1 2\n3 4\n");
    Matrix matrix;
    input >> matrix;

    assert(input.good() || input.eof());
    assert((matrix == Matrix{{1.0f, 2.0f}, {3.0f, 4.0f}}));

    std::stringstream output;
    output << matrix;
    assert(output.str() == "2 2\n1 2\n3 4");
}

void test_failed_stream_input_preserves_matrix() {
    const Matrix original{{9.0f, 8.0f}, {7.0f, 6.0f}};
    Matrix matrix = original;

    std::stringstream incomplete_input("2 2\n1 2\n3\n");
    incomplete_input >> matrix;
    assert(incomplete_input.fail());
    assert(matrix == original);

    std::stringstream invalid_input("2 2\n1 x\n3 4\n");
    invalid_input >> matrix;
    assert(invalid_input.fail());
    assert(matrix == original);
}

void test_addition_and_subtraction() {
    const Matrix lhs{{1.0f, 2.0f}, {3.0f, 4.0f}};
    const Matrix rhs{{5.0f, 6.0f}, {7.0f, 8.0f}};

    assert((lhs + rhs == Matrix{{6.0f, 8.0f}, {10.0f, 12.0f}}));
    assert((rhs - lhs == Matrix{{4.0f, 4.0f}, {4.0f, 4.0f}}));

    Matrix compound = lhs;
    compound += rhs;
    assert((compound == Matrix{{6.0f, 8.0f}, {10.0f, 12.0f}}));

    compound -= rhs;
    assert(compound == lhs);
}

void test_multiplication() {
    const Matrix lhs{{1.0f, 2.0f, 3.0f}, {4.0f, 5.0f, 6.0f}};
    const Matrix rhs{{7.0f, 8.0f}, {9.0f, 10.0f}, {11.0f, 12.0f}};

    assert((lhs * rhs == Matrix{{58.0f, 64.0f}, {139.0f, 154.0f}}));

    Matrix compound = lhs;
    compound *= rhs;
    assert((compound == Matrix{{58.0f, 64.0f}, {139.0f, 154.0f}}));
}

void test_scalar_operations() {
    const Matrix matrix{{1.0f, 2.0f}, {3.0f, 4.0f}};

    assert((matrix + 2.0f == Matrix{{3.0f, 4.0f}, {5.0f, 6.0f}}));
    assert((2.0f + matrix == Matrix{{3.0f, 4.0f}, {5.0f, 6.0f}}));
    assert((matrix - 1.0f == Matrix{{0.0f, 1.0f}, {2.0f, 3.0f}}));
    assert((10.0f - matrix == Matrix{{9.0f, 8.0f}, {7.0f, 6.0f}}));
    assert((matrix * 2.0f == Matrix{{2.0f, 4.0f}, {6.0f, 8.0f}}));
    assert((2.0f * matrix == Matrix{{2.0f, 4.0f}, {6.0f, 8.0f}}));
    assert((matrix / 2.0f == Matrix{{0.5f, 1.0f}, {1.5f, 2.0f}}));

    Matrix compound = matrix;
    compound += 1.0f;
    assert((compound == Matrix{{2.0f, 3.0f}, {4.0f, 5.0f}}));

    compound -= 1.0f;
    assert(compound == matrix);

    compound *= 2.0f;
    assert((compound == Matrix{{2.0f, 4.0f}, {6.0f, 8.0f}}));

    compound /= 2.0f;
    assert(compound == matrix);

    expect_throw<std::invalid_argument>([&matrix] {
        const Matrix result = matrix / 0.0f;
        (void)result;
    });
}

void test_division_through_inverse() {
    const Matrix lhs{{2.0f, 4.0f}, {6.0f, 8.0f}};
    const Matrix rhs{{2.0f, 0.0f}, {0.0f, 4.0f}};
    const Matrix expected{{1.0f, 1.0f}, {3.0f, 2.0f}};

    assert(lhs / rhs == expected);

    Matrix compound = lhs;
    compound /= rhs;
    assert(compound == expected);
}

void test_comparison_uses_epsilon() {
    const Matrix exact{{1.0f, 2.0f}};
    const Matrix close{{1.0f + Matrix::epsilon() / 2.0f, 2.0f - Matrix::epsilon() / 2.0f}};
    const Matrix far{{1.0f + Matrix::epsilon() * 10.0f, 2.0f}};

    assert(exact == close);
    assert(exact != far);
    assert((exact != Matrix{{1.0f}, {2.0f}}));
}

void test_self_assignment_and_aliasing() {
    Matrix matrix{{1.0f, 2.0f}, {3.0f, 4.0f}};

    matrix = matrix;
    assert((matrix == Matrix{{1.0f, 2.0f}, {3.0f, 4.0f}}));

    matrix += matrix;
    assert((matrix == Matrix{{2.0f, 4.0f}, {6.0f, 8.0f}}));

    Matrix square{{1.0f, 2.0f}, {3.0f, 4.0f}};
    square *= square;
    assert((square == Matrix{{7.0f, 10.0f}, {15.0f, 22.0f}}));
}

void test_transpose() {
    const Matrix matrix{{1.0f, 2.0f, 3.0f}, {4.0f, 5.0f, 6.0f}};
    const Matrix transposed = !matrix;

    assert((transposed == Matrix{{1.0f, 4.0f}, {2.0f, 5.0f}, {3.0f, 6.0f}}));
}

void test_power() {
    const Matrix fibonacci_base{{1.0f, 1.0f}, {1.0f, 0.0f}};
    const Matrix diagonal{{2.0f, 0.0f}, {0.0f, 3.0f}};

    assert((fibonacci_base ^ 0) == Matrix::identity(2));
    assert((fibonacci_base ^ 1) == fibonacci_base);
    assert(((fibonacci_base ^ 4) == Matrix{{5.0f, 3.0f}, {3.0f, 2.0f}}));
    assert(((diagonal ^ 5) == Matrix{{32.0f, 0.0f}, {0.0f, 243.0f}}));
}

void test_inverse() {
    const Matrix matrix{{4.0f, 7.0f}, {2.0f, 6.0f}};
    const Matrix inverse = ~matrix;
    const Matrix row_swap{{0.0f, 1.0f}, {1.0f, 0.0f}};

    assert((inverse == Matrix{{0.6f, -0.7f}, {-0.2f, 0.4f}}));
    assert(matrix * inverse == Matrix::identity(2));
    assert((~row_swap) == row_swap);
}

void test_index_access() {
    Matrix matrix(2, 2, 0.0f);
    matrix[{1, 0}] = 7.0f;

    assert(std::fabs(matrix[{1, 0}] - 7.0f) <= Matrix::epsilon());

    const Matrix constant{{1.0f, 2.0f}, {3.0f, 4.0f}};
    assert(std::fabs(constant[{0, 1}] - 2.0f) <= Matrix::epsilon());

    expect_throw<std::out_of_range>([&matrix] { (void)matrix[{3, 0}]; });

    expect_throw<std::out_of_range>([&matrix] { (void)matrix[{0, 3}]; });
}

void test_errors_for_incompatible_sizes() {
    const Matrix small(2, 2, 1.0f);
    const Matrix large(3, 3, 2.0f);
    const Matrix incompatible_for_product(1, 3, 1.0f);

    expect_throw<std::invalid_argument>([&small, &large] {
        const Matrix result = small + large;
        (void)result;
    });

    expect_throw<std::invalid_argument>([&small, &large] {
        const Matrix result = small - large;
        (void)result;
    });

    expect_throw<std::invalid_argument>([&small, &incompatible_for_product] {
        const Matrix result = small * incompatible_for_product;
        (void)result;
    });

    expect_throw<std::invalid_argument>([&small, &incompatible_for_product] {
        const Matrix result = small / incompatible_for_product;
        (void)result;
    });
}

void test_compound_operations_throw() {
    const Matrix original{{1.0f, 2.0f}, {3.0f, 4.0f}};
    const Matrix larger(3, 3, 1.0f);
    const Matrix incompatible_for_product(1, 3, 1.0f);
    const Matrix singular{{1.0f, 2.0f}, {2.0f, 4.0f}};

    Matrix result = original;
    expect_throw<std::invalid_argument>([&result, &larger] { result += larger; });
    assert(result == original);

    expect_throw<std::invalid_argument>([&result, &larger] { result -= larger; });
    assert(result == original);

    expect_throw<std::invalid_argument>(
        [&result, &incompatible_for_product] { result *= incompatible_for_product; });
    assert(result == original);

    expect_throw<std::runtime_error>([&result, &singular] { result /= singular; });
    assert(result == original);

    expect_throw<std::invalid_argument>([&result] { result /= 0.0f; });
    assert(result == original);
}

void test_matrix_division_errors() {
    const Matrix matrix{{1.0f, 2.0f}, {3.0f, 4.0f}};
    const Matrix wide(2, 3, 1.0f);
    const Matrix invertible{{1.0f, 0.0f}, {0.0f, 1.0f}};
    const Matrix singular{{1.0f, 2.0f}, {2.0f, 4.0f}};
    const Matrix non_square(2, 3, 1.0f);

    expect_throw<std::runtime_error>([&matrix, &singular] {
        const Matrix result = matrix / singular;
        (void)result;
    });

    expect_throw<std::invalid_argument>([&matrix, &non_square] {
        const Matrix result = matrix / non_square;
        (void)result;
    });

    expect_throw<std::invalid_argument>([&wide, &invertible] {
        const Matrix result = wide / invertible;
        (void)result;
    });
}

void test_singular_inverse_throws() {
    const Matrix singular{{1.0f, 2.0f}, {2.0f, 4.0f}};

    expect_throw<std::runtime_error>([&singular] {
        const Matrix inverse = ~singular;
        (void)inverse;
    });
}

void test_non_square_inverse_throws() {
    const Matrix non_square(2, 3, 1.0f);

    expect_throw<std::invalid_argument>([&non_square] {
        const Matrix inverse = ~non_square;
        (void)inverse;
    });
}

void test_invalid_power_throws() {
    const Matrix non_square(2, 3, 1.0f);
    const Matrix square{{1.0f, 0.0f}, {0.0f, 1.0f}};

    expect_throw<std::invalid_argument>([&non_square] {
        const Matrix result = non_square ^ 2;
        (void)result;
    });

    expect_throw<std::invalid_argument>([&square] {
        const Matrix result = square ^ -1;
        (void)result;
    });
}

} // namespace

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"creation and basic properties", test_creation_and_basic_properties},
        {"initializer list, copy and assignment", test_initializer_list_copy_and_assignment},
        {"bad initializer list throws", test_bad_initializer_list_throws},
        {"stream input and output", test_stream_input_and_output},
        {"failed stream input preserves matrix", test_failed_stream_input_preserves_matrix},
        {"addition and subtraction", test_addition_and_subtraction},
        {"multiplication", test_multiplication},
        {"scalar operations", test_scalar_operations},
        {"division through inverse", test_division_through_inverse},
        {"comparison uses epsilon", test_comparison_uses_epsilon},
        {"self-assignment and aliasing", test_self_assignment_and_aliasing},
        {"transpose", test_transpose},
        {"power", test_power},
        {"inverse", test_inverse},
        {"index access", test_index_access},
        {"incompatible sizes throw", test_errors_for_incompatible_sizes},
        {"compound operations throw", test_compound_operations_throw},
        {"matrix division errors throw", test_matrix_division_errors},
        {"singular inverse throws", test_singular_inverse_throws},
        {"non-square inverse throws", test_non_square_inverse_throws},
        {"invalid power throws", test_invalid_power_throws},
    };

    std::cout << std::unitbuf;

    for (const auto& [name, test] : tests) {
        std::cout << "[RUN] " << name << '\n';
        test();
        std::cout << "[OK]  " << name << '\n';
    }

    std::cout << "\nAll matrix tests passed.\n";
    return 0;
}
