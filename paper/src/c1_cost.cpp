// c1_cost.cpp  Cost of each way of reaching the floating point unit from C++ (ns per operation).
#include <cfenv>
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <boost/numeric/interval.hpp>
#include "fpu.hpp"

#define NOINLINE __attribute__((noinline))
constexpr long N = 20000000;
static volatile double sink;

NOINLINE void imul_cfenv(double a1, double a2, double b1, double b2, double& lo, double& hi) {
    std::fesetround(FE_DOWNWARD); lo = a1 * b1;
    std::fesetround(FE_UPWARD);   hi = a2 * b2;
    std::fesetround(FE_TONEAREST);
}
NOINLINE void imul_opaque(double a1, double a2, double b1, double b2, double& lo, double& hi) {
    using namespace fpu;
    { rounding_scope d(rounding::down); lo = mul(a1, b1); }
    { rounding_scope u(rounding::up);   hi = mul(a2, b2); }
}
NOINLINE void imul_static(double a1, double a2, double b1, double b2, double& lo, double& hi) {
    lo = fpu::mul_down(a1, b1); hi = fpu::mul_up(a2, b2);
}
NOINLINE void imul_boost(double a1, double a2, double b1, double b2, double& lo, double& hi) {
    using I = boost::numeric::interval<double>;
    I r = I(a1, a2) * I(b1, b2);
    lo = r.lower(); hi = r.upper();
}

template <class F> double time_ns(F f) {
    double best = 1e30;
    for (int r = 0; r < 5; ++r) {
        auto t0 = std::chrono::steady_clock::now();
        f();
        auto t1 = std::chrono::steady_clock::now();
        best = std::min(best, std::chrono::duration<double, std::nano>(t1 - t0).count() / N);
    }
    return best;
}

int main() {
    double y = 1e-9;
    auto row = [](const char* name, double ns) { std::printf("%s,%.3f\n", name, ns); };
    row("loop_add_operator", time_ns([&] { double x = 1; for (long i = 0; i < N; ++i) x += y; sink = x; }));
    row("long_double_add", time_ns([&] { long double x = 1; for (long i = 0; i < N; ++i) x += y; sink = double(x); }));
    row("float128_add", time_ns([&] { __float128 x = 1; for (long i = 0; i < N; ++i) x += y; sink = double(x); }));
    row("fegetround", time_ns([&] { int s = 0; for (long i = 0; i < N; ++i) { s += std::fegetround(); asm volatile("" ::: "memory"); } sink = s; }));
    row("fesetround", time_ns([&] { for (long i = 0; i < N; ++i) std::fesetround(FE_TONEAREST); }));
    row("fetestexcept", time_ns([&] { int s = 0; for (long i = 0; i < N; ++i) { s += std::fetestexcept(FE_OVERFLOW); asm volatile("" ::: "memory"); } sink = s; }));
    row("feclearexcept", time_ns([&] { for (long i = 0; i < N; ++i) std::feclearexcept(FE_OVERFLOW); }));
    row("fegetenv_fesetenv", time_ns([&] { std::fenv_t e; for (long i = 0; i < N; ++i) { std::fegetenv(&e); std::fesetenv(&e); } }));
    row("intrinsic_mm_getcsr", time_ns([&] { unsigned s = 0; for (long i = 0; i < N; ++i) s += _mm_getcsr(); sink = s; }));
    row("intrinsic_mm_setcsr", time_ns([&] { for (long i = 0; i < N; ++i) _mm_setcsr(0x1F80); }));
    row("asm_stmxcsr", time_ns([&] { unsigned s = 0; for (long i = 0; i < N; ++i) s += fpu::mxcsr(); sink = s; }));
    row("asm_ldmxcsr", time_ns([&] { for (long i = 0; i < N; ++i) fpu::set_mxcsr(0x1F80); }));
    row("rounding_scope", time_ns([&] { double x = 1; for (long i = 0; i < N; ++i) { fpu::rounding_scope r(fpu::rounding::up); x = fpu::add(x, y); } sink = x; }));
    row("asm_opaque_add", time_ns([&] { double x = 1; for (long i = 0; i < N; ++i) x = fpu::add(x, y); sink = x; }));
    row("avx512_static_add", time_ns([&] { double x = 1; for (long i = 0; i < N; ++i) x = fpu::add_down(x, y); sink = x; }));
    double lo, hi;
    row("imul_cfenv", time_ns([&] { double x = 1; for (long i = 0; i < N; ++i) { imul_cfenv(x, x, 1.5, 1.5, lo, hi); x = lo * 1e-300 + 1; } sink = x; }));
    row("imul_opaque_scope", time_ns([&] { double x = 1; for (long i = 0; i < N; ++i) { imul_opaque(x, x, 1.5, 1.5, lo, hi); x = lo * 1e-300 + 1; } sink = x; }));
    row("imul_avx512_static", time_ns([&] { double x = 1; for (long i = 0; i < N; ++i) { imul_static(x, x, 1.5, 1.5, lo, hi); x = lo * 1e-300 + 1; } sink = x; }));
    row("imul_boost_interval", time_ns([&] { double x = 1; for (long i = 0; i < N; ++i) { imul_boost(x, x, 1.5, 1.5, lo, hi); x = lo * 1e-300 + 1; } sink = x; }));
}
