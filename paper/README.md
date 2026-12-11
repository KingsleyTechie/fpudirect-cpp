# Paper artifacts

Code and raw results of the paper *Reaching the Floating Point Unit from C++:
Standard Environment Functions, Inline Assembly and AVX512 Static Rounding
under GCC and Clang, with Guaranteed Bounds for Clinical Formulas*.

The programs are kept exactly as used for the paper and use the earlier
`include/fpu.hpp` in this folder, not the library header.

| File | Research question |
|---|---|
| `src/c2_interval.cpp` | RQ1: clearance bounds by six methods in eleven builds |
| `src/c3_semantics.cpp`, `src/c6_raii.cpp` | RQ2: constants, flags, threads, exceptions |
| `src/c5_libm.cpp` | RQ3: `<cmath>` under directed rounding |
| `src/c1_cost.cpp`, `src/c8_subnormal.cpp` | RQ4: cost, subnormal numbers |
| `src/c4_precision.cpp` | RQ5: precision of each type, x87 FSIN and FSQRT |
| `src/c7_ckd.cpp` | case study: CKD stage enclosure |
| `verify_cg.py` | exact rational check of every bound |

```bash
./run.sh     # g++, clang++, libquadmath, Boost headers, python3 + numpy, AVX512 CPU
```

Timings depend on the machine; validity percentages and bit patterns do not.
