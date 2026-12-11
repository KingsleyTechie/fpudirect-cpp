// c5_libm.cpp  Do <cmath> functions give valid lower and upper bounds when called under
// FE_DOWNWARD and FE_UPWARD?  Reference values come from libquadmath.
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <random>
#include <quadmath.h>

using F = double (*)(double);
using Q = __float128 (*)(__float128);
struct Fn { const char* name; F f; Q q; double lo, hi; };

static double f_exp(double x) { return std::exp(x); }
static double f_log(double x) { return std::log(x); }
static double f_sin(double x) { return std::sin(x); }
static double f_cbrt(double x) { return std::cbrt(x); }
static double f_atan(double x) { return std::atan(x); }
static double f_sqrt(double x) { return std::sqrt(x); }
static double f_pow25(double x) { return std::pow(x, 2.5); }
static __float128 q_pow25(__float128 x) { return powq(x, 2.5Q); }

int main() {
    Fn fns[] = {{"exp", f_exp, expq, -20, 20}, {"log", f_log, logq, 1e-3, 1e3}, {"sin", f_sin, sinq, -10, 10},
                {"cbrt", f_cbrt, cbrtq, 0, 1e3}, {"atan", f_atan, atanq, -10, 10}, {"pow(x,2.5)", f_pow25, q_pow25, 0, 100},
                {"sqrt", f_sqrt, sqrtq, 0, 1e3}};
    std::mt19937_64 g(2026);
    const int n = 1000000;
    for (auto& fn : fns) {
        volatile F call = fn.f;                    // prevents the optimiser from merging the two calls
        std::uniform_real_distribution<double> u(fn.lo, fn.hi);
        long valid = 0, lo_eq_hi = 0, near_ok = 0;
        for (int i = 0; i < n; ++i) {
            double x = u(g);
            std::fesetround(FE_DOWNWARD); double lo = call(x);
            std::fesetround(FE_UPWARD);   double hi = call(x);
            std::fesetround(FE_TONEAREST); double nr = call(x);
            __float128 ref = fn.q((__float128)x);
            valid += ((__float128)lo <= ref && ref <= (__float128)hi);
            lo_eq_hi += (lo == hi);
            double refd = (double)ref;
            near_ok += (std::fabs(nr - refd) <= std::fabs(std::nextafter(refd, INFINITY) - refd));
        }
        std::printf("%s,%.4f,%.4f,%.4f\n", fn.name, 100.0 * valid / n, 100.0 * lo_eq_hi / n, 100.0 * near_ok / n);
    }
}
