// fpudirect/fpu.hpp
// Direct access to the x86_64 floating point unit from C++.
//
//   layer 1  registers       mxcsr(), set_mxcsr(), x87_control(), rounding(), flags() ...
//   layer 2  opaque ops      add(), sub(), mul(), div(), sqrt(): one instruction, current mode,
//                            never folded, merged or moved by the optimiser
//   layer 3  directed ops    add_down(), mul_up(), ...: AVX512 static rounding when the CPU
//                            supports it, otherwise an MXCSR switch inside one asm block
//
// Requires GCC or Clang on x86_64. Header only.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Clement Barisua Ndeekor and Nnaemeka Kingsley Ugwumba
#pragma once

#if !defined(__x86_64__)
#error "fpudirect supports x86_64 only"
#endif
#if !defined(__GNUC__)
#error "fpudirect needs GCC or Clang (inline assembly and target attributes)"
#endif

#include <cstdint>
#include <cstdlib>
#include <immintrin.h>

namespace fpudirect {

/// IEEE 754 rounding directions, encoded as in MXCSR bits 13 and 14.
enum class rounding : std::uint32_t { nearest = 0, down = 1, up = 2, toward_zero = 3 };

/// Sticky exception flags, in the bit layout shared by MXCSR and the x87 status word.
enum flag : std::uint32_t {
    invalid = 1u << 0,
    denormal = 1u << 1,
    divide_by_zero = 1u << 2,
    overflow = 1u << 3,
    underflow = 1u << 4,
    inexact = 1u << 5,
    errors = invalid | divide_by_zero | overflow,  ///< flags that usually mean a defect
    all_flags = 0x3Fu,
};

// ===========================================================================
// Layer 1: registers
// ===========================================================================

/// MXCSR of the calling thread.
inline std::uint32_t mxcsr() noexcept {
    std::uint32_t v;
    asm volatile("stmxcsr %0" : "=m"(v) : : "memory");
    return v;
}

/// Writes MXCSR. Bits 16 to 31 are reserved and must be zero; they are cleared here.
inline void set_mxcsr(std::uint32_t v) noexcept {
    v &= 0xFFFFu;
    asm volatile("ldmxcsr %0" : : "m"(v) : "memory");
}

/// x87 control word.
inline std::uint16_t x87_control() noexcept {
    std::uint16_t v;
    asm volatile("fnstcw %0" : "=m"(v) : : "memory");
    return v;
}

/// Writes the x87 control word.
inline void set_x87_control(std::uint16_t v) noexcept {
    asm volatile("fldcw %0" : : "m"(v) : "memory");
}

/// x87 status word.
inline std::uint16_t x87_status() noexcept {
    std::uint16_t v;
    asm volatile("fnstsw %0" : "=a"(v) : : "memory");
    return v;
}

/// Sets the x87 precision control field to 24, 53 or 64 bits (affects long double).
/// Returns false and changes nothing for any other value.
inline bool set_x87_precision(int bits) noexcept {
    std::uint16_t pc;
    switch (bits) {
        case 24: pc = 0; break;
        case 53: pc = 2; break;
        case 64: pc = 3; break;
        default: return false;
    }
    set_x87_control(static_cast<std::uint16_t>((x87_control() & ~0x0300u) | (static_cast<std::uint32_t>(pc) << 8u)));
    return true;
}

/// Rounding mode of the calling thread.
inline rounding current_rounding() noexcept { return rounding((mxcsr() >> 13) & 3u); }

/// Sets the rounding mode of MXCSR and of the x87 control word for the calling thread.
/// Ordinary operators are not guaranteed to honour it after optimisation; see README.
inline void set_rounding(rounding m) noexcept {
    auto r = static_cast<std::uint32_t>(m);
    set_mxcsr((mxcsr() & ~0x6000u) | (r << 13));
    set_x87_control(static_cast<std::uint16_t>((x87_control() & ~0x0C00u) | (r << 10)));
}

/// Union of the sticky flags of MXCSR and of the x87 status word.
inline std::uint32_t flags() noexcept { return (mxcsr() | x87_status()) & all_flags; }

/// Clears the sticky flags of both units.
inline void clear_flags() noexcept {
    set_mxcsr(mxcsr() & ~all_flags);
    asm volatile("fnclex" : : : "memory");
}

/// True if invalid, divide by zero or overflow was raised since the last clear.
inline bool error_raised() noexcept { return (flags() & errors) != 0; }

/// True when flush to zero (bit 15) or denormals are zero (bit 6) is set,
/// as programs built with -Ofast do at start up.
inline bool flush_to_zero_enabled() noexcept { return (mxcsr() & 0x8040u) != 0; }

/// RAII scope for the rounding mode: restores the mode on exit, also when an exception
/// propagates. Flags raised inside the scope are kept.
class rounding_scope {
public:
    explicit rounding_scope(rounding m) noexcept : saved_mxcsr_(mxcsr()), saved_x87_(x87_control()) {
        set_rounding(m);
    }
    ~rounding_scope() {
        set_mxcsr((mxcsr() & all_flags) | (saved_mxcsr_ & ~std::uint32_t(all_flags)));
        set_x87_control(saved_x87_);
    }
    rounding_scope(const rounding_scope&) = delete;
    rounding_scope& operator=(const rounding_scope&) = delete;

private:
    std::uint32_t saved_mxcsr_;
    std::uint16_t saved_x87_;
};

// ===========================================================================
// Layer 2: opaque operations in the current mode
// ===========================================================================
// "asm volatile" with a memory clobber is executed exactly where it is written.

#define FPUDIRECT_OPAQUE(name, insn)                                                   \
    inline double name(double a, double b) noexcept {                                  \
        asm volatile(insn " %1, %0" : "+x"(a) : "x"(b) : "memory");                    \
        return a;                                                                      \
    }
FPUDIRECT_OPAQUE(add, "addsd")
FPUDIRECT_OPAQUE(sub, "subsd")
FPUDIRECT_OPAQUE(mul, "mulsd")
FPUDIRECT_OPAQUE(div, "divsd")
#undef FPUDIRECT_OPAQUE

inline double sqrt(double a) noexcept {
    asm volatile("sqrtsd %0, %0" : "+x"(a) : : "memory");
    return a;
}

// ===========================================================================
// Layer 3: directed operations (always correct, independent of the caller's mode)
// ===========================================================================
namespace detail {

/// True when AVX512F is usable (CPU and operating system) and not disabled
/// with the environment variable FPUDIRECT_NO_AVX512.
inline bool use_avx512() noexcept {
    static const bool value = [] {
        __builtin_cpu_init();
        return __builtin_cpu_supports("avx512f") && std::getenv("FPUDIRECT_NO_AVX512") == nullptr;
    }();
    return value;
}

// SSE2 version: switch MXCSR, one instruction, restore MXCSR, all in one asm block.
// Flags raised by the instruction are discarded, as with AVX512 {sae}.
#define FPUDIRECT_SSE_DIRECTED(name, insn, rc)                                          \
    inline double name(double a, double b) noexcept {                                  \
        std::uint32_t old = mxcsr();                                                   \
        std::uint32_t tmp = (old & ~0x6000u) | (rc);                                   \
        asm volatile("ldmxcsr %2\n\t" insn " %1, %0\n\tldmxcsr %3"                     \
                     : "+x"(a) : "x"(b), "m"(tmp), "m"(old) : "memory");               \
        return a;                                                                      \
    }
FPUDIRECT_SSE_DIRECTED(sse_add_down, "addsd", 0x2000u)
FPUDIRECT_SSE_DIRECTED(sse_add_up, "addsd", 0x4000u)
FPUDIRECT_SSE_DIRECTED(sse_sub_down, "subsd", 0x2000u)
FPUDIRECT_SSE_DIRECTED(sse_sub_up, "subsd", 0x4000u)
FPUDIRECT_SSE_DIRECTED(sse_mul_down, "mulsd", 0x2000u)
FPUDIRECT_SSE_DIRECTED(sse_mul_up, "mulsd", 0x4000u)
FPUDIRECT_SSE_DIRECTED(sse_div_down, "divsd", 0x2000u)
FPUDIRECT_SSE_DIRECTED(sse_div_up, "divsd", 0x4000u)
FPUDIRECT_SSE_DIRECTED(sse_sqrt_down2, "sqrtsd", 0x2000u)
FPUDIRECT_SSE_DIRECTED(sse_sqrt_up2, "sqrtsd", 0x4000u)
#undef FPUDIRECT_SSE_DIRECTED

// AVX512 version: the rounding direction is part of the instruction (EVEX static rounding).
#define FPUDIRECT_AVX512_DIRECTED(name, intr, rc)                                       \
    __attribute__((target("avx512f"))) inline double name(double a, double b) noexcept { \
        return _mm_cvtsd_f64(intr(_mm_set_sd(a), _mm_set_sd(b), (rc) | _MM_FROUND_NO_EXC)); \
    }
FPUDIRECT_AVX512_DIRECTED(avx_add_down, _mm_add_round_sd, _MM_FROUND_TO_NEG_INF)
FPUDIRECT_AVX512_DIRECTED(avx_add_up, _mm_add_round_sd, _MM_FROUND_TO_POS_INF)
FPUDIRECT_AVX512_DIRECTED(avx_sub_down, _mm_sub_round_sd, _MM_FROUND_TO_NEG_INF)
FPUDIRECT_AVX512_DIRECTED(avx_sub_up, _mm_sub_round_sd, _MM_FROUND_TO_POS_INF)
FPUDIRECT_AVX512_DIRECTED(avx_mul_down, _mm_mul_round_sd, _MM_FROUND_TO_NEG_INF)
FPUDIRECT_AVX512_DIRECTED(avx_mul_up, _mm_mul_round_sd, _MM_FROUND_TO_POS_INF)
FPUDIRECT_AVX512_DIRECTED(avx_div_down, _mm_div_round_sd, _MM_FROUND_TO_NEG_INF)
FPUDIRECT_AVX512_DIRECTED(avx_div_up, _mm_div_round_sd, _MM_FROUND_TO_POS_INF)
FPUDIRECT_AVX512_DIRECTED(avx_sqrt_down2, _mm_sqrt_round_sd, _MM_FROUND_TO_NEG_INF)
FPUDIRECT_AVX512_DIRECTED(avx_sqrt_up2, _mm_sqrt_round_sd, _MM_FROUND_TO_POS_INF)
#undef FPUDIRECT_AVX512_DIRECTED

}  // namespace detail

#define FPUDIRECT_DISPATCH(name)                                                       \
    inline double name(double a, double b) noexcept {                                  \
        return detail::use_avx512() ? detail::avx_##name(a, b) : detail::sse_##name(a, b); \
    }
FPUDIRECT_DISPATCH(add_down)
FPUDIRECT_DISPATCH(add_up)
FPUDIRECT_DISPATCH(sub_down)
FPUDIRECT_DISPATCH(sub_up)
FPUDIRECT_DISPATCH(mul_down)
FPUDIRECT_DISPATCH(mul_up)
FPUDIRECT_DISPATCH(div_down)
FPUDIRECT_DISPATCH(div_up)
#undef FPUDIRECT_DISPATCH

/// Square root rounded toward minus infinity.
inline double sqrt_down(double a) noexcept {
    return detail::use_avx512() ? detail::avx_sqrt_down2(a, a) : detail::sse_sqrt_down2(a, a);
}
/// Square root rounded toward plus infinity.
inline double sqrt_up(double a) noexcept {
    return detail::use_avx512() ? detail::avx_sqrt_up2(a, a) : detail::sse_sqrt_up2(a, a);
}

/// True when the directed operations use AVX512 static rounding.
inline bool static_rounding() noexcept { return detail::use_avx512(); }

// ===========================================================================
// Raw x87 instructions (study and legacy reproduction only)
// ===========================================================================

/// Hardware FSIN. Inaccurate near multiples of pi (errors above 1e15 ulp). Do not use for results.
inline double x87_fsin(double a) noexcept {
    long double r = a;
    asm volatile("fsin" : "+t"(r) : : "memory");
    return static_cast<double>(r);
}
/// Hardware FSQRT followed by a store to double (double rounding, ~240 per million differ).
inline double x87_fsqrt(double a) noexcept {
    long double r = a;
    asm volatile("fsqrt" : "+t"(r) : : "memory");
    return static_cast<double>(r);
}

}  // namespace fpudirect
