// clearance_bounds.cpp
// Creatinine clearance (Cockcroft and Gault) with a guaranteed enclosure that
// carries the uncertainty of the creatinine assay and of the ward scale.
// SPDX-License-Identifier: MIT
#include <cstdio>
#include <iostream>

#include "fpudirect/fpudirect.hpp"

using fpudirect::interval;

static int band(double c) { return c < 30 ? 0 : c < 60 ? 1 : 2; }
static const char* const band_name[] = {"below 30", "30 to 60", "60 and above"};

int main() {
    struct Patient { double age, weight, creatinine; };
    const Patient patients[] = {{45, 82.0, 1.10}, {67, 58.3, 1.13}, {72, 70.5, 1.95}, {81, 49.8, 1.40}};
    std::printf("static rounding: %s\n\n", fpudirect::static_rounding() ? "AVX512" : "SSE2 fallback");
    for (const auto& p : patients) {
        const interval w(p.weight - 0.5, p.weight + 0.5);            // scale  +/- 0.5 kg
        const interval s(p.creatinine - 0.05, p.creatinine + 0.05);  // assay  +/- 0.05 mg/dL
        const interval crcl = (140 - interval(p.age)) * w / (72 * s);
        const int lo = band(crcl.lo());
        const int hi = band(crcl.hi());
        std::cout << "age " << p.age << ", weight " << p.weight << " kg, creatinine " << p.creatinine
                  << " mg/dL\n  clearance " << crcl << " mL/min\n  band: "
                  << (lo == hi ? band_name[lo] : "UNDETERMINED by the measurements") << "\n";
    }
}
