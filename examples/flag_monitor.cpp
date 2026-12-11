// flag_monitor.cpp
// One test of the sticky exception flags after a batch of plain C++ arithmetic.
// Results are stored, so the compiler cannot delete the operations that raise flags.
// SPDX-License-Identifier: MIT
#include <cstddef>
#include <cstdio>
#include <vector>

#include "fpudirect/fpu.hpp"

int main() {
    const std::size_t n = 1000000;
    std::vector<double> height(n), weight(n), bmi(n);
    for (std::size_t i = 0; i < n; ++i) {
        height[i] = 1.50 + static_cast<double>(i % 50) * 0.01;
        weight[i] = 50 + static_cast<double>(i % 70);
    }
    height[777777] = 0;  // a data entry error

    fpudirect::clear_flags();
    for (std::size_t i = 0; i < n; ++i) bmi[i] = weight[i] / (height[i] * height[i]);
    const auto f = fpudirect::flags();

    if (f & fpudirect::errors) {
        std::puts("batch rejected:");
        if (f & fpudirect::divide_by_zero) std::puts("  division by zero");
        if (f & fpudirect::invalid) std::puts("  invalid operation");
        if (f & fpudirect::overflow) std::puts("  overflow");
    } else {
        std::puts("batch accepted");
    }
    if (fpudirect::flush_to_zero_enabled())
        std::puts("warning: flush to zero is on (built with -Ofast?); tiny values are lost");
    std::printf("record 777777: %g\n", bmi[777777]);
}
