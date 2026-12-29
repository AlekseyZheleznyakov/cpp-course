#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>

#include <chrono>
#include <iostream>

#include "Matrix.h"

int main() {
    using clock = std::chrono::steady_clock;

    const Matrix base{{1.0f, 1.0f}, {0.0f, 1.0f}};
    constexpr int kExponent = 1 << 27;
    constexpr int kRepeats = 16;
    const Matrix expected{{1.0f, static_cast<float>(kExponent)}, {0.0f, 1.0f}};

    const auto start = clock::now();

    for (int repeat = 0; repeat < kRepeats; ++repeat) {
        const Matrix powered = base ^ kExponent;
        assert(powered == expected);
    }

    const auto finish = clock::now();
    const auto elapsed_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(finish - start).count();

    std::cout << "Large matrix powers finished in " << elapsed_ms
              << " ms. This test is designed to require fast exponentiation.\n";

    return 0;
}
