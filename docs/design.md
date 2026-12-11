# Design

## The problem with `<cfenv>`

The C++ abstract machine has no notion of a rounding mode. `fesetround` is an
ordinary library call; arithmetic on local variables does not depend on it as
far as the optimiser knows. GCC 13.3 at `-O2` compiled a lower and an upper bound
written with `fesetround` and operators into:

```
call    fesetround      ; DOWNWARD
call    fesetround      ; UPWARD
call    fesetround      ; DOWNWARD
vsubsd                  ; 140 - age
vmulsd                  ; 72 * scr
vmulsd                  ; (140 - age) * weight
vdivsd                  ; lo = num / den
call    fesetround      ; UPWARD
call    fesetround      ; DOWNWARD
call    fesetround      ; UPWARD
vmovsd  8(%rsp), %xmm1  ; hi = lo
```

`#pragma STDC FENV_ACCESS ON` is ignored by GCC (with `-Wall`: *ignoring
'#pragma STDC FENV_ACCESS'*) and `-frounding-math` does not stop this merge.
Clang honours the pragma, `-frounding-math` and `-ffp-model=strict` by emitting
LLVM constrained floating point intrinsics.

## Three layers

**Layer 1, registers.** `stmxcsr`/`ldmxcsr`, `fnstcw`/`fldcw`, `fnstsw` in
`asm volatile` statements; the writers declare a `"memory"` clobber.
`rounding_scope` saves both control registers and restores them in its
destructor, keeping any flags raised inside the scope.

**Layer 2, opaque operations.** `asm volatile("mulsd %1, %0" : "+x"(a) : "x"(b) : "memory")`.
The compiler cannot constant fold the instruction, cannot merge two of them and
cannot move one across another volatile statement such as a write to MXCSR.

**Layer 3, directed operations.** The direction is part of the operation:

* With AVX512F: `_mm_mul_round_sd(a, b, _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC)`
  compiles to one `vmulsd` with static rounding and suppress all exceptions.
  The functions carry `__attribute__((target("avx512f")))`, so the header needs
  no `-mavx512f` and the binary still runs on older CPUs.
* Without AVX512F: one asm block loads an MXCSR with the requested rounding
  field, executes the instruction and reloads the caller's MXCSR. Nothing can be
  scheduled between the three instructions. Flags raised by the instruction are
  discarded with the reload, matching `{sae}`.

The choice is made once per process by `__builtin_cpu_supports("avx512f")`,
which also checks that the operating system saves the AVX512 state.
`FPUDIRECT_NO_AVX512` forces the SSE2 path.

## Intervals

`interval` stores two doubles and uses only layer 3, so its results do not
depend on the caller's mode, on threads or on compiler options. Multiplication
and division take the minimum and maximum of the four directed products or
quotients. `from_decimal` converts the text twice with `strtod` inside a
`rounding_scope`; glibc's `strtod` rounds in the current mode.

## What is deliberately not provided

* Directed `exp`, `log`, `pow`, `sin`: glibc's `sin` and `atan` ignore the
  rounding mode, and `exp`, `pow` and `cbrt` gave valid bounds for only 85 to
  98.6 % of arguments in our measurements. A correct version needs correctly
  rounded algorithms.
* A "make operators honour the mode" switch: no such thing exists in GCC.
