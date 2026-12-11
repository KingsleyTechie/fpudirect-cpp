// rounding_scope.cpp
// Why fesetround with ordinary operators is unsafe, and what to write instead.
// Build this file with -O2 and compare the two lines it prints.
// SPDX-License-Identifier: MIT
#include <cfenv>
#include <cstdio>
#include <cstdlib>

#include "fpudirect/fpu.hpp"

__attribute__((noinline)) static void with_cfenv(double a, double b, double& lo, double& hi) {
    std::fesetround(FE_DOWNWARD); lo = a / b;
    std::fesetround(FE_UPWARD);   hi = a / b;       // the optimiser may reuse a / b from above
    std::fesetround(FE_TONEAREST);
}

__attribute__((noinline)) static void with_fpudirect(double a, double b, double& lo, double& hi) {
    lo = fpudirect::div_down(a, b);                  // the direction is part of the operation
    hi = fpudirect::div_up(a, b);
}

int main(int argc, char** argv) {
    const double a = argc > 1 ? std::atof(argv[1]) : 1.0, b = argc > 2 ? std::atof(argv[2]) : 3.0;
    double lo, hi;
    with_cfenv(a, b, lo, hi);
    std::printf("cfenv + operators : [%.17g, %.17g]%s\n", lo, hi, lo == hi ? "   <- not an enclosure" : "");
    with_fpudirect(a, b, lo, hi);
    std::printf("fpudirect         : [%.17g, %.17g]\n", lo, hi);
}
