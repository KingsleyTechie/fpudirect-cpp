// c4_precision.cpp  10^7 doses of 0.1 mL in every C++ type, x87 precision control,
// and the raw x87 FSIN and FSQRT instructions.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>
#include <vector>
#include <quadmath.h>
#include "fpu.hpp"

#define NOINLINE __attribute__((noinline))
using clk = std::chrono::steady_clock;
static long N;

static void report(const char* name, __float128 v, double ns) {
    char a[64], b[64];
    quadmath_snprintf(a, sizeof a, "%.36Qe", v);
    quadmath_snprintf(b, sizeof b, "%.36Qe", (__float128)(double)v);
    std::printf("%s,%s,%s,%.4f\n", name, a, b, ns);
}
template <class T> NOINLINE T naive(T x) { T s = 0; for (long i = 0; i < N; ++i) s += x; return s; }
NOINLINE double kahan(double x) {
    double s = 0, c = 0;
    for (long i = 0; i < N; ++i) { double y = x - c, t = s + y; c = (t - s) - y; s = t; }
    return s;
}
template <class F> auto timed(F f, double& ns) {
    auto t0 = clk::now(); auto r = f(); auto t1 = clk::now();
    ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / N;
    return r;
}

int main(int argc, char** argv) {
    double x = std::atof(argv[1]); N = std::atol(argv[2]);
    double ns;
    { __float128 r = timed([&] { return (__float128)(naive<float>(float(x))); }, ns); report("float", r, ns); }
    { __float128 r = timed([&] { return (__float128)(naive<double>(x)); }, ns); report("double", r, ns); }
    const std::uint16_t pcs[3] = {0x037F, 0x027F, 0x007F};
    const char* pcn[3] = {"long_double_pc64", "long_double_pc53", "long_double_pc24"};
    std::uint16_t cw0 = fpu::x87_control();
    for (int k = 0; k < 3; ++k) {
        fpu::set_x87_control(pcs[k]);
        long double r = timed([&] { return naive<long double>(x); }, ns);
        fpu::set_x87_control(cw0);
        report(pcn[k], r, ns);
    }
    { __float128 r = timed([&] { return (__float128)(naive<__float128>(x)); }, ns); report("float128", r, ns); }
    { __float128 r = timed([&] { return (__float128)(kahan(x)); }, ns); report("kahan_double", r, ns); }
    std::vector<double> v(N, x);
    { __float128 r = timed([&] { return (__float128)(std::accumulate(v.begin(), v.end(), 0.0)); }, ns); report("std_accumulate", r, ns); }

    // raw x87 instructions
    if (argc > 3) {
        std::mt19937_64 g(42);
        std::uniform_real_distribution<double> u(0, 1);
        long dif = 0, dif_sqrtl = 0, n = 10000000;
        for (long i = 0; i < n; ++i) {
            double y = (1 + u(g)) * std::ldexp(1.0, int(u(g) * 200) - 100);
            dif += fpu::x87_fsqrt(y) != std::sqrt(y);
            dif_sqrtl += double(std::sqrt((long double)y)) != std::sqrt(y);
        }
        std::printf("fsqrt_double_rounding,%ld,%ld,%ld\n", n, dif, dif_sqrtl);
        double worst = 0; long kw = 0;
        for (long k = 1; k <= 100000; ++k) {
            double y = (double)(k * strtoflt128("3.14159265358979323846264338327950288", nullptr));
            double ref = (double)sinq((__float128)y);
            double e = std::fabs(fpu::x87_fsin(y) - ref) / (std::nextafter(std::fabs(ref), 1e300) - std::fabs(ref));
            if (e > worst) { worst = e; kw = k; }
        }
        std::printf("fsin_worst_ulp,%.4e,%ld\n", worst, kw);
    }
}
