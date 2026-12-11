// c7_ckd.cpp  CKD stage from the 2021 CKD-EPI creatinine equation with assay uncertainty,
// enclosed with AVX-512 static rounding and outward rounded powers.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include <quadmath.h>
#include "fpu.hpp"

struct I { double lo, hi; };
// outward enclosure of x^a for x > 0 from a 113 bit power (two steps of safety margin)
static I pow_out(I x, double a) {
    __float128 p1 = powq((__float128)x.lo, (__float128)a), p2 = powq((__float128)x.hi, (__float128)a);
    __float128 pl = p1 < p2 ? p1 : p2, ph = p1 < p2 ? p2 : p1;
    double l = (double)pl, h = (double)ph;
    l = std::nextafter(std::nextafter(l, -INFINITY), -INFINITY);
    h = std::nextafter(std::nextafter(h, INFINITY), INFINITY);
    return {l, h};
}
static I mul(I a, I b) { return {fpu::mul_down(a.lo, b.lo), fpu::mul_up(a.hi, b.hi)}; }   // positive intervals
static int stage(double g) { return g >= 90 ? 1 : g >= 60 ? 2 : g >= 45 ? 3 : g >= 30 ? 4 : g >= 15 ? 5 : 6; }

int main() {
    const int n = 100000;
    std::vector<double> in(3 * n);
    FILE* f = std::fopen("data/cg.bin", "rb");
    if (!f || std::fread(in.data(), 8, in.size(), f) != in.size()) return 1;
    std::fclose(f);
    std::mt19937_64 g(11);
    std::bernoulli_distribution female(0.5);
    long cnt[7] = {0}, amb[7] = {0};
    const double ds = 0.05;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < n; ++i) {
        double age = in[i], scr = in[2 * n + i];
        bool fem = female(g);
        double kappa = fem ? 0.7 : 0.9, alpha = fem ? -0.241 : -0.302;
        I s{fpu::sub_down(scr, ds), fpu::add_up(scr, ds)};
        I r{fpu::div_down(s.lo, kappa), fpu::div_up(s.hi, kappa)};                 // Scr / kappa
        I mn{std::fmin(r.lo, 1.0), std::fmin(r.hi, 1.0)}, mx{std::fmax(r.lo, 1.0), std::fmax(r.hi, 1.0)};
        I p1 = pow_out(mn, alpha), p2 = pow_out(mx, -1.200), p3 = pow_out(I{0.9938, 0.9938}, age);
        I e = mul(mul(mul(I{142, 142}, p1), p2), p3);
        if (fem) e = mul(e, I{1.012, 1.012});
        double point = 142 * std::pow(std::fmin(scr / kappa, 1.0), alpha) * std::pow(std::fmax(scr / kappa, 1.0), -1.200) *
                       std::pow(0.9938, age) * (fem ? 1.012 : 1.0);
        int sp = stage(point);
        cnt[sp]++;
        if (stage(e.lo) != stage(e.hi)) amb[sp]++;
    }
    auto t1 = std::chrono::steady_clock::now();
    long tc = 0, ta = 0;
    const char* names[7] = {"", "G1", "G2", "G3a", "G3b", "G4", "G5"};
    for (int k = 1; k <= 6; ++k) { std::printf("%s,%ld,%ld,%.2f\n", names[k], cnt[k], amb[k], cnt[k] ? 100.0 * amb[k] / cnt[k] : 0.0); tc += cnt[k]; ta += amb[k]; }
    std::printf("all,%ld,%ld,%.2f,%.1f\n", tc, ta, 100.0 * ta / tc, std::chrono::duration<double, std::nano>(t1 - t0).count() / n);
}
