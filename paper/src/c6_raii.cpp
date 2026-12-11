// c6_raii.cpp  Rounding mode after an exception leaves a directed region.
#include <cfenv>
#include <cstdio>
#include <stdexcept>
#include "fpu.hpp"

double checked_ratio(double a, double b) {          // manual style
    std::fesetround(FE_UPWARD);
    if (b == 0) throw std::domain_error("zero volume");
    double r = a / b;
    std::fesetround(FE_TONEAREST);
    return r;
}
double checked_ratio_scope(double a, double b) {    // RAII style
    fpu::rounding_scope up(fpu::rounding::up);
    if (b == 0) throw std::domain_error("zero volume");
    return fpu::div(a, b);
}
int main() {
    try { checked_ratio(1, 0); } catch (const std::exception&) {}
    std::printf("manual fesetround after exception,%d\n", int(fpu::mode()));
    std::fesetround(FE_TONEAREST);
    try { checked_ratio_scope(1, 0); } catch (const std::exception&) {}
    std::printf("rounding_scope after exception,%d\n", int(fpu::mode()));
}
