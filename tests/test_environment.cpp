// test_environment.cpp  Rounding mode, RAII scope, flags, registers, threads, x87 precision.
// SPDX-License-Identifier: MIT
#include <cfenv>
#include <stdexcept>
#include <thread>

#include "check.hpp"
#include "fpudirect/fpu.hpp"

using namespace fpudirect;

static double throwing_up_region() {
    rounding_scope up(rounding::up);
    throw std::runtime_error("failure inside a directed region");
}

int main() {
    for (rounding m : {rounding::nearest, rounding::down, rounding::up, rounding::toward_zero}) {
        set_rounding(m);
        EXPECT(current_rounding() == m);
        EXPECT(((x87_control() >> 10) & 3u) == static_cast<unsigned>(m));
    }
    set_rounding(rounding::nearest);

    volatile double one = 1, three = 3, zero = 0, big = 1e300;
    {
        rounding_scope d(rounding::down);
        EXPECT(div(one, three) == div_down(1, 3));   // opaque op honours the current mode
    }
    {
        rounding_scope u(rounding::up);
        EXPECT(div(one, three) == div_up(1, 3));
    }
    EXPECT(current_rounding() == rounding::nearest);

    try { throwing_up_region(); } catch (const std::exception&) {}
    EXPECT(current_rounding() == rounding::nearest);   // restored during unwinding

    clear_flags();
    EXPECT(flags() == 0);
    volatile double r = mul(big, big);
    (void)r;
    EXPECT((flags() & overflow) != 0);
    EXPECT(error_raised());
    clear_flags();
    r = div(one, zero);
    EXPECT((flags() & divide_by_zero) != 0);
    clear_flags();
    r = add(one, one);
    EXPECT(!error_raised());

    EXPECT((mxcsr() & 0x1F80u) == 0x1F80u);          // all exceptions masked
    EXPECT(flush_to_zero_enabled() == ((mxcsr() & 0x8040u) != 0));

    // a new thread inherits the floating point environment of its creator on Linux
    int child = -1;
    {
        rounding_scope up(rounding::up);
        std::thread t([&] { child = static_cast<int>(current_rounding()); });
        t.join();
    }
    EXPECT(child == static_cast<int>(rounding::up));

    // x87 precision control changes long double sums
    double s8 = 0;
    for (int i = 0; i < 100000; ++i) s8 = add(s8, 0.1);
    EXPECT(set_x87_precision(53));
    volatile long double s53 = 0;
    for (int i = 0; i < 100000; ++i) s53 = s53 + 0.1;
    EXPECT(set_x87_precision(64));
    volatile long double s64 = 0;
    for (int i = 0; i < 100000; ++i) s64 = s64 + 0.1;
    EXPECT(static_cast<double>(s53) == s8);
    EXPECT(static_cast<double>(s64) != s8);
    EXPECT(!set_x87_precision(32));
    return check::summary("test_environment");
}
