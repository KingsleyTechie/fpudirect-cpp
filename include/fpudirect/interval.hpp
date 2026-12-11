// fpudirect/interval.hpp
// Interval arithmetic with guaranteed enclosures, built on the directed
// operations of fpu.hpp. Every result contains the exact real result for all
// real arguments inside the operands, at every optimisation level.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Clement Barisua Ndeekor and Nnaemeka Kingsley Ugwumba
#pragma once

#include <algorithm>
#include <cerrno>
#include <cfenv>
#include <cmath>
#include <cstdlib>
#include <ostream>
#include <stdexcept>
#include <string>

#include "fpu.hpp"

namespace fpudirect {

class interval {
public:
    /// The interval [0, 0].
    interval() noexcept = default;

    /// The degenerate interval [x, x].
    interval(double x) : interval(x, x) {}  // NOLINT: implicit on purpose, so 2.0 * i works

    /// The interval [lo, hi]. Throws std::invalid_argument if lo > hi or a bound is NaN.
    interval(double lo, double hi) : lo_(lo), hi_(hi) {
        if (!(lo <= hi)) throw std::invalid_argument("fpudirect::interval: requires lo <= hi");
    }

    /// The narrowest interval containing a decimal number given as text, e.g. "0.1".
    /// The text is converted twice by strtod, under round down and round up
    /// (glibc's strtod honours the rounding mode).
    static interval from_decimal(const std::string& text) {
        double lo, hi;
        {
            rounding_scope s(rounding::down);
            lo = parse(text);
        }
        {
            rounding_scope s(rounding::up);
            hi = parse(text);
        }
        return {lo, hi};
    }

    double lo() const noexcept { return lo_; }
    double hi() const noexcept { return hi_; }

    /// hi - lo rounded upward.
    double width() const noexcept { return sub_up(hi_, lo_); }
    /// A point inside the interval, close to its centre.
    double mid() const noexcept { return std::clamp(lo_ + (hi_ - lo_) / 2, lo_, hi_); }
    bool contains(double v) const noexcept { return lo_ <= v && v <= hi_; }
    bool contains(const interval& o) const noexcept { return lo_ <= o.lo_ && o.hi_ <= hi_; }

    friend interval operator+(const interval& x, const interval& y) noexcept {
        return raw(add_down(x.lo_, y.lo_), add_up(x.hi_, y.hi_));
    }
    friend interval operator-(const interval& x, const interval& y) noexcept {
        return raw(sub_down(x.lo_, y.hi_), sub_up(x.hi_, y.lo_));
    }
    friend interval operator-(const interval& x) noexcept { return raw(-x.hi_, -x.lo_); }

    friend interval operator*(const interval& x, const interval& y) noexcept {
        const double l = std::min({mul_down(x.lo_, y.lo_), mul_down(x.lo_, y.hi_),
                                   mul_down(x.hi_, y.lo_), mul_down(x.hi_, y.hi_)});
        const double h = std::max({mul_up(x.lo_, y.lo_), mul_up(x.lo_, y.hi_),
                                   mul_up(x.hi_, y.lo_), mul_up(x.hi_, y.hi_)});
        return raw(l, h);
    }

    /// Throws std::domain_error if the divisor contains zero.
    friend interval operator/(const interval& x, const interval& y) {
        if (y.lo_ <= 0 && y.hi_ >= 0) throw std::domain_error("fpudirect::interval: divisor contains zero");
        const double l = std::min({div_down(x.lo_, y.lo_), div_down(x.lo_, y.hi_),
                                   div_down(x.hi_, y.lo_), div_down(x.hi_, y.hi_)});
        const double h = std::max({div_up(x.lo_, y.lo_), div_up(x.lo_, y.hi_),
                                   div_up(x.hi_, y.lo_), div_up(x.hi_, y.hi_)});
        return raw(l, h);
    }

    interval& operator+=(const interval& o) noexcept { return *this = *this + o; }
    interval& operator-=(const interval& o) noexcept { return *this = *this - o; }
    interval& operator*=(const interval& o) noexcept { return *this = *this * o; }
    interval& operator/=(const interval& o) { return *this = *this / o; }

    friend bool operator==(const interval& x, const interval& y) noexcept {
        return x.lo_ == y.lo_ && x.hi_ == y.hi_;
    }
    friend bool operator!=(const interval& x, const interval& y) noexcept { return !(x == y); }

    friend std::ostream& operator<<(std::ostream& os, const interval& x) {
        const auto p = os.precision(17);
        os << '[' << x.lo_ << ", " << x.hi_ << ']';
        os.precision(p);
        return os;
    }

private:
    static interval raw(double lo, double hi) noexcept {
        interval r;
        r.lo_ = lo;
        r.hi_ = hi;
        return r;
    }
    static double parse(const std::string& text) {
        errno = 0;
        char* end = nullptr;
        const double v = std::strtod(text.c_str(), &end);
        if (end == text.c_str() || *end != '\0' || errno == ERANGE)
            throw std::invalid_argument("fpudirect::interval::from_decimal: not a finite number: " + text);
        return v;
    }

    double lo_ = 0;
    double hi_ = 0;
};

/// Interval square root. Throws std::domain_error for negative values.
inline interval sqrt(const interval& x) {
    if (x.lo() < 0) throw std::domain_error("fpudirect::sqrt: negative values");
    return {sqrt_down(x.lo()), sqrt_up(x.hi())};
}

}  // namespace fpudirect
