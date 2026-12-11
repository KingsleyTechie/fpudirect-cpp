// c8_subnormal.cpp  Cost and effect of subnormal numbers with and without FTZ and DAZ (layer 1).
#include <chrono>
#include <cstdio>
#include <vector>
#include <algorithm>
#include "fpu.hpp"

static volatile double sink;
static double run(const std::vector<double>& v, double m, double& out) {
    double best = 1e30;
    for (int r = 0; r < 5; ++r) {
        auto t0 = std::chrono::steady_clock::now();
        double s = 0;
        for (double x : v) s += x * m;          // one multiply and one add per element
        auto t1 = std::chrono::steady_clock::now();
        out = s;
        best = std::min(best, std::chrono::duration<double, std::nano>(t1 - t0).count() / v.size());
    }
    sink = out;
    return best;
}
int main() {
    const std::size_t n = 2000000;
    std::vector<double> normal(n, 1.5e-300), sub(n, 1.5e-310);
    std::uint32_t base = fpu::mxcsr() & ~0x3Fu;
    double out;
    for (int mode = 0; mode < 2; ++mode) {
        fpu::set_mxcsr(mode ? (base | 0x8040u) : (base & ~0x8040u));   // FTZ bit 15, DAZ bit 6
        const char* tag = mode ? "ftz_daz" : "default";
        double t = run(normal, 0.5, out); std::printf("%s,normal,%.3f,%.6e\n", tag, t, out);
        t = run(sub, 0.5, out);           std::printf("%s,subnormal,%.3f,%.6e\n", tag, t, out);
        // likelihood of 105 independent findings with probability 0.001 each
        double p = 1; for (int i = 0; i < 105; ++i) p *= 1e-3;
        std::printf("%s,likelihood_105,%.6e,flags=%02x\n", tag, p, fpu::flags());
        fpu::clear_flags();
    }
    fpu::set_mxcsr(base);
}
