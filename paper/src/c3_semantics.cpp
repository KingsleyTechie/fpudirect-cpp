// c3_semantics.cpp  Constant folding, removed and merged operations, and threads.
#include <cfenv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include "fpu.hpp"

static bool ovf() { return std::fetestexcept(FE_OVERFLOW) != 0; }

int main(int argc, char** argv) {
    double one = std::atof(argc > 1 ? argv[1] : "1"), three = 3;
    std::uint64_t b;
    auto hex = [&](const char* tag, double v) { std::memcpy(&b, &v, 8); std::printf("%s,%016llx\n", tag, (unsigned long long)b); };

    // A. constant folding
    constexpr double third_constexpr = 1.0 / 3.0;
    std::fesetround(FE_UPWARD);
    double q_fold = 1.0 / 3.0;
    double q_run = one / three;
    std::fesetround(FE_TONEAREST);
    hex("A1 constexpr 1/3", third_constexpr);
    hex("A2 literal 1/3 under UP", q_fold);
    hex("A3 runtime 1/3 under UP", q_run);
    hex("A4 runtime 1/3 after return to NEAREST", one / three);

    // B. an overflowing product whose result is never used
    std::feclearexcept(FE_ALL_EXCEPT);
    double big = 1e300 * one; big = big * big;
    std::printf("B1 flag from unused overflowing product,%d\n", ovf());
    std::feclearexcept(FE_ALL_EXCEPT);
    double kept = 1e300 * one; kept = kept * kept;
    std::printf("B2 flag from used overflowing product,%d\n", ovf());

    // E. the same expression again after the flags are cleared
    std::feclearexcept(FE_ALL_EXCEPT);
    double again = 1e300 * one; again = again * again;
    std::printf("E1 flag from repeated overflowing product,%d\n", ovf());

    // T. a thread created while the parent runs in round upward
    std::fesetround(FE_UPWARD);
    int child = -1;
    std::thread t([&] { child = std::fegetround() == FE_UPWARD ? 1 : 0; });
    t.join();
    std::fesetround(FE_TONEAREST);
    std::printf("T1 new std::thread inherits UP,%d\n", child);
    std::printf("values,%g,%g,%08x\n", kept, again, fpu::mxcsr());
}
