// fpu.hpp  Direct access to the x86-64 floating point unit from C++.
// Three access layers: (1) raw registers through inline assembly,
// (2) operations the optimiser cannot move or merge, (3) AVX-512 static rounding.
#pragma once
#include <cstdint>
#include <immintrin.h>

namespace fpu {

enum class rounding : std::uint32_t { nearest = 0, down = 1, up = 2, toward_zero = 3 };

// ---- layer 1: registers -------------------------------------------------
inline std::uint32_t mxcsr() noexcept {
    std::uint32_t v;
    asm volatile("stmxcsr %0" : "=m"(v));
    return v;
}
inline void set_mxcsr(std::uint32_t v) noexcept {
    asm volatile("ldmxcsr %0" : : "m"(v) : "memory");
}
inline std::uint16_t x87_control() noexcept {
    std::uint16_t v;
    asm volatile("fnstcw %0" : "=m"(v));
    return v;
}
inline void set_x87_control(std::uint16_t v) noexcept {
    asm volatile("fldcw %0" : : "m"(v) : "memory");
}
inline std::uint16_t x87_status() noexcept {
    std::uint16_t v;
    asm volatile("fnstsw %0" : "=a"(v));
    return v;
}
inline rounding mode() noexcept { return rounding((mxcsr() >> 13) & 3u); }
inline void set_mode(rounding m) noexcept {
    set_mxcsr((mxcsr() & ~0x6000u) | (std::uint32_t(m) << 13));
}
inline std::uint32_t flags() noexcept { return (mxcsr() | x87_status()) & 0x3Fu; }
inline void clear_flags() noexcept {
    set_mxcsr(mxcsr() & ~0x3Fu);
    asm volatile("fnclex" ::: "memory");
}

// RAII scope: the previous mode is restored even when an exception leaves the block.
class rounding_scope {
    std::uint32_t saved_;
public:
    explicit rounding_scope(rounding m) noexcept : saved_(mxcsr()) { set_mode(m); }
    ~rounding_scope() { set_mxcsr((mxcsr() & 0x3Fu) | (saved_ & ~0x3Fu)); }
    rounding_scope(const rounding_scope&) = delete;
    rounding_scope& operator=(const rounding_scope&) = delete;
};

// ---- layer 2: opaque operations -----------------------------------------
// "asm volatile" with a "memory" clobber is executed exactly where it is written:
// it cannot be folded, merged with an identical operation or moved across a mode change.
#define FPU_OPAQUE_BINOP(name, insn)                                             \
    inline double name(double a, double b) noexcept {                            \
        asm volatile(insn " %1, %0" : "+x"(a) : "x"(b) : "memory");              \
        return a;                                                                \
    }
FPU_OPAQUE_BINOP(add, "addsd")
FPU_OPAQUE_BINOP(sub, "subsd")
FPU_OPAQUE_BINOP(mul, "mulsd")
FPU_OPAQUE_BINOP(div, "divsd")
#undef FPU_OPAQUE_BINOP
inline double sqrt(double a) noexcept {
    asm volatile("sqrtsd %0, %0" : "+x"(a) : : "memory");
    return a;
}

// ---- layer 3: AVX-512 static rounding (no mode change at all) -----------
#ifdef __AVX512F__
#define FPU_STATIC(name, intr, rc)                                               \
    inline double name(double a, double b) noexcept {                            \
        return _mm_cvtsd_f64(intr(_mm_set_sd(a), _mm_set_sd(b),                  \
                                  rc | _MM_FROUND_NO_EXC));                      \
    }
FPU_STATIC(add_down, _mm_add_round_sd, _MM_FROUND_TO_NEG_INF)
FPU_STATIC(add_up,   _mm_add_round_sd, _MM_FROUND_TO_POS_INF)
FPU_STATIC(sub_down, _mm_sub_round_sd, _MM_FROUND_TO_NEG_INF)
FPU_STATIC(sub_up,   _mm_sub_round_sd, _MM_FROUND_TO_POS_INF)
FPU_STATIC(mul_down, _mm_mul_round_sd, _MM_FROUND_TO_NEG_INF)
FPU_STATIC(mul_up,   _mm_mul_round_sd, _MM_FROUND_TO_POS_INF)
FPU_STATIC(div_down, _mm_div_round_sd, _MM_FROUND_TO_NEG_INF)
FPU_STATIC(div_up,   _mm_div_round_sd, _MM_FROUND_TO_POS_INF)
#undef FPU_STATIC
inline double sqrt_down(double a) noexcept {
    __m128d v = _mm_set_sd(a);
    return _mm_cvtsd_f64(_mm_sqrt_round_sd(v, v, _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC));
}
inline double sqrt_up(double a) noexcept {
    __m128d v = _mm_set_sd(a);
    return _mm_cvtsd_f64(_mm_sqrt_round_sd(v, v, _MM_FROUND_TO_POS_INF | _MM_FROUND_NO_EXC));
}
#endif

// ---- x87 instructions ---------------------------------------------------
inline double x87_fsin(double a) noexcept {
    long double r = a;
    asm volatile("fsin" : "+t"(r));
    return double(r);
}
inline double x87_fsqrt(double a) noexcept {
    long double r = a;
    asm volatile("fsqrt" : "+t"(r));
    return double(r);
}

} // namespace fpu
