// test_interval.cpp  Interval algebra, errors and a clinical formula checked exactly.
// SPDX-License-Identifier: MIT
#include <cstdint>
#include <cstring>
#include <random>
#include <sstream>

#include "check.hpp"
#include "fpudirect/interval.hpp"

using Q = __float128;
using fpudirect::interval;

static std::uint64_t bits(double x) { std::uint64_t b; std::memcpy(&b, &x, 8); return b; }

int main() {
    const interval x(1, 2), y(-3, 0.5);
    EXPECT((x + y) == interval(-2, 2.5));
    EXPECT((x * y) == interval(-6, 1));
    EXPECT((-y) == interval(-0.5, 3));
    EXPECT(sqrt(interval(4, 9)) == interval(2, 3));
    const interval third = 1.0 / interval(3);
    EXPECT(third.lo() < third.hi() && third.contains(1.0 / 3));
    EXPECT(third.width() > 0 && third.width() < 1e-16);

    const interval t = interval::from_decimal("0.1");
    EXPECT(bits(t.lo()) == 0x3FB9999999999999ull);
    EXPECT(bits(t.hi()) == 0x3FB999999999999Aull);
    EXPECT(interval::from_decimal("0.5") == interval(0.5));

    bool threw = false;
    try { (void)(x / y); } catch (const std::domain_error&) { threw = true; }
    EXPECT(threw);
    threw = false;
    try { interval bad(2, 1); (void)bad; } catch (const std::invalid_argument&) { threw = true; }
    EXPECT(threw);

    // Cockcroft and Gault clearance: lo <= num/den <= hi  <=>  lo*den <= num <= hi*den (exact in Q)
    std::mt19937_64 g(7);
    std::uniform_int_distribution<int> age_d(18, 95);
    std::uniform_real_distribution<double> w_d(35, 180), s_d(0.4, 6.0);
    long bad = 0;
    for (int i = 0; i < 100000; ++i) {
        const double age = age_d(g), w = w_d(g), s = s_d(g);
        const interval c = (140 - interval(age)) * w / (72 * interval(s));
        const Q num = (140 - (Q)age) * (Q)w, den = 72 * (Q)s;
        bad += !((Q)c.lo() * den <= num && num <= (Q)c.hi() * den);
    }
    EXPECT(bad == 0);

    std::ostringstream os;
    os << interval(1, 2);
    EXPECT(os.str() == "[1, 2]");
    return check::summary("test_interval");
}
