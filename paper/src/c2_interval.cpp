// c2_interval.cpp  Lower and upper bounds of CrCl = (140 - age) * weight / (72 * creatinine)
// computed six ways; operands are held in local variables, the usual style of C++ code.
#include <cfenv>
#include <cstdio>
#include <vector>
#include "fpu.hpp"
#ifdef USE_BOOST
#include <boost/numeric/interval.hpp>
#endif

#define NOINLINE __attribute__((noinline))
constexpr int N = 100000;

// M1: <cfenv> with ordinary operators
NOINLINE void m_cfenv(double a, double w, double s, double& lo, double& hi) {
    std::fesetround(FE_DOWNWARD); double num = (140 - a) * w;
    std::fesetround(FE_UPWARD);   double den = 72 * s;
    std::fesetround(FE_DOWNWARD); lo = num / den;
    std::fesetround(FE_UPWARD);   num = (140 - a) * w;
    std::fesetround(FE_DOWNWARD); den = 72 * s;
    std::fesetround(FE_UPWARD);   hi = num / den;
    std::fesetround(FE_TONEAREST);
}
// M2: the same code under "#pragma STDC FENV_ACCESS ON" (C99/C++ way to declare mode use)
NOINLINE void m_pragma(double a, double w, double s, double& lo, double& hi) {
#ifndef NO_PRAGMA   // clang rejects the pragma under -Ofast
#pragma STDC FENV_ACCESS ON
#endif
    std::fesetround(FE_DOWNWARD); double num = (140 - a) * w;
    std::fesetround(FE_UPWARD);   double den = 72 * s;
    std::fesetround(FE_DOWNWARD); lo = num / den;
    std::fesetround(FE_UPWARD);   num = (140 - a) * w;
    std::fesetround(FE_DOWNWARD); den = 72 * s;
    std::fesetround(FE_UPWARD);   hi = num / den;
    std::fesetround(FE_TONEAREST);
}
// M3: volatile temporaries, a common folk remedy
NOINLINE void m_volatile(double a, double w, double s, double& lo, double& hi) {
    volatile double num, den;
    std::fesetround(FE_DOWNWARD); num = (140 - a) * w;
    std::fesetround(FE_UPWARD);   den = 72 * s;
    std::fesetround(FE_DOWNWARD); lo = num / den;
    std::fesetround(FE_UPWARD);   num = (140 - a) * w;
    std::fesetround(FE_DOWNWARD); den = 72 * s;
    std::fesetround(FE_UPWARD);   hi = num / den;
    std::fesetround(FE_TONEAREST);
}
// M4: mode set through MXCSR, arithmetic through opaque inline assembly
NOINLINE void m_opaque(double a, double w, double s, double& lo, double& hi) {
    using namespace fpu;
    { rounding_scope r(rounding::down); double num = mul(sub(140, a), w);
      double den; { rounding_scope u(rounding::up); den = mul(72, s); }
      lo = div(num, den); }
    { rounding_scope r(rounding::up); double num = mul(sub(140, a), w);
      double den; { rounding_scope d(rounding::down); den = mul(72, s); }
      hi = div(num, den); }
}
// M5: AVX-512 static rounding
NOINLINE void m_static(double a, double w, double s, double& lo, double& hi) {
    using namespace fpu;
    lo = div_down(mul_down(140 - a, w), mul_up(72, s));
    hi = div_up(mul_up(140 - a, w), mul_down(72, s));
}
// M6: Boost.Interval (rounding mode switched by the library)
NOINLINE void m_boost(double a, double w, double s, double& lo, double& hi) {
#ifdef USE_BOOST
    using I = boost::numeric::interval<double>;
    I r = (I(140) - I(a)) * I(w) / (I(72) * I(s));
    lo = r.lower(); hi = r.upper();
#else
    lo = hi = 0; (void)a; (void)w; (void)s;
#endif
}

int main() {
    std::vector<double> in(3 * N), lo(6 * N), hi(6 * N);
    FILE* f = std::fopen("data/cg.bin", "rb");
    if (!f || std::fread(in.data(), 8, in.size(), f) != in.size()) return 1;
    std::fclose(f);
    void (*methods[6])(double, double, double, double&, double&) =
        {m_cfenv, m_pragma, m_volatile, m_opaque, m_static, m_boost};
    for (int m = 0; m < 6; ++m)
        for (int i = 0; i < N; ++i)
            methods[m](in[i], in[N + i], in[2 * N + i], lo[m * N + i], hi[m * N + i]);
    f = std::fopen("results/c2_out.bin", "wb");
    std::fwrite(lo.data(), 8, lo.size(), f); std::fwrite(hi.data(), 8, hi.size(), f);
    std::fclose(f);
}
