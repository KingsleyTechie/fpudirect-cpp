// test_directed.cpp  Directed operations enclose the exact result, in every rounding mode
// of the caller. Sums and products of two doubles are exact in __float128.
// SPDX-License-Identifier: MIT
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>

#include "check.hpp"
#include "fpudirect/fpu.hpp"

using Q = __float128;
using namespace fpudirect;

static std::uint64_t bits(double x) { std::uint64_t b; std::memcpy(&b, &x, 8); return b; }

int main() {
    std::printf("AVX512 static rounding in use: %d\n", static_rounding());
    std::mt19937_64 g(123);
    std::uniform_real_distribution<double> u(-0.5, 0.5);
    std::uniform_int_distribution<int> e(-30, 30);
    const rounding modes[] = {rounding::nearest, rounding::down, rounding::up, rounding::toward_zero};
    for (rounding m : modes) {
        set_rounding(m);
        long bad_add = 0, bad_mul = 0, bad_div = 0, bad_sqrt = 0, bad_adj = 0;
        for (int i = 0; i < 200000; ++i) {
            const double a = std::ldexp(u(g), e(g)), b = std::ldexp(u(g), e(g));
            if (b == 0) continue;
            Q ex = (Q)a + (Q)b;
            double lo = add_down(a, b), hi = add_up(a, b);
            bad_add += !((Q)lo <= ex && ex <= (Q)hi);
            bad_adj += !(lo == hi || std::nextafter(lo, std::numeric_limits<double>::max()) == hi);
            ex = (Q)a * (Q)b;
            lo = mul_down(a, b); hi = mul_up(a, b);
            bad_mul += !((Q)lo <= ex && ex <= (Q)hi);
            lo = div_down(a, b); hi = div_up(a, b);      // a/b in [lo,hi] <=> lo*b <= a <= hi*b (b > 0)
            if (b > 0) bad_div += !((Q)lo * b <= a && a <= (Q)hi * b);
            else       bad_div += !((Q)lo * b >= a && a >= (Q)hi * b);
            const double c = std::fabs(a);
            lo = sqrt_down(c); hi = sqrt_up(c);
            bad_sqrt += !((Q)lo * lo <= c && c <= (Q)hi * hi);
        }
        EXPECT(bad_add == 0);
        EXPECT(bad_adj == 0);
        EXPECT(bad_mul == 0);
        EXPECT(bad_div == 0);
        EXPECT(bad_sqrt == 0);
        EXPECT(current_rounding() == m);   // directed operations leave the caller's mode alone
    }
    set_rounding(rounding::nearest);
    EXPECT(bits(div_down(1, 3)) == 0x3FD5555555555555ull);
    EXPECT(bits(div_up(1, 3)) == 0x3FD5555555555556ull);
    // the same expression in two directions must give two different results (no merging)
    volatile double one = 1, three = 3;
    const double d = div_down(one, three), up = div_up(one, three);
    EXPECT(d < up);
    return check::summary("test_directed");
}
