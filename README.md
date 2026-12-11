# fpudirect for C++

[![CI](https://github.com/KingsleyTechie/fpudirect-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/KingsleyTechie/fpudirect-cpp/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![C++17](https://img.shields.io/badge/C%2B%2B-17%2F20-00599C)
![Header only](https://img.shields.io/badge/header--only-yes-success)
![Platform](https://img.shields.io/badge/platform-linux--x86__64-lightgrey)

**Header only access to the x86_64 floating point unit: directed rounding that
no compiler option can break, exception flags of both units, and raw MXCSR and
x87 registers — for GCC and Clang.**

`<cfenv>` looks like the answer, but the accompanying paper measured otherwise.
Interval bounds of a clinical formula written with `fesetround` and ordinary
operators were valid for **0.08 %** of 100,000 patients under GCC at `-O2`
(with or without `-frounding-math`, and GCC ignores `#pragma STDC FENV_ACCESS`),
and for **0.23 %** under Clang at plain `-O2`. `volatile` temporaries gave 27.7 %.

`fpudirect` makes the direction part of each operation, so it holds at `-O0`,
`-O3` and `-Ofast`, in GCC and in Clang:

```cpp
#include <fpudirect/fpudirect.hpp>
using fpudirect::interval;

interval weight(58.3 - 0.5, 58.3 + 0.5);              // ward scale  ± 0.5 kg
interval creat(1.13 - 0.05, 1.13 + 0.05);             // assay       ± 0.05 mg/dL
interval crcl = (140 - interval(67)) * weight / (72 * creat);   // Cockcroft and Gault
std::cout << crcl;   // [49.663370998116747, 55.200617283950642]  — guaranteed
```

On CPUs with AVX512 each directed operation is **one instruction with static
rounding** (`vmulsd {rd-sae}`): no mode switch, nothing to restore, nothing for
another thread to see. Elsewhere an MXCSR switch and the operation run inside a
single `asm volatile` block.

---

## Contents

- [Features](#features)
- [Installation](#installation)
- [Usage](#usage)
- [How it works](#how-it-works)
- [What the measurements say](#what-the-measurements-say)
- [Rules for numerical code](#rules-for-numerical-code)
- [API reference](#api-reference)
- [Reproducing the paper](#reproducing-the-paper)
- [Citing](#citing)

## Features

| You need | `<cfenv>` + operators | fpudirect |
|---|---|---|
| Guaranteed enclosures after optimisation | GCC: no · Clang: only with pragma or `-ffp-model=strict` | always (`interval`, `mul_down`, …) |
| Mode restored when an exception is thrown | no | `rounding_scope` (RAII) |
| Flags of SSE and x87 in one call | `fetestexcept` | `flags()` |
| Cost of an interval product (g++ `-O2`) | 24.7 ns, and wrong | **4.8 ns** (AVX512) |
| Detect `-Ofast` flush to zero at run time | no | `flush_to_zero_enabled()` |
| x87 precision control for `long double` | no | `set_x87_precision(53)` |

## Installation

Header only. Requirements: GCC 9+ or Clang 10+, C++17, Linux on x86_64.

```bash
git clone https://github.com/KingsleyTechie/fpudirect-cpp.git
cmake -S fpudirect-cpp -B build && cmake --build build && ctest --test-dir build
cmake --install build --prefix /usr/local        # optional
```

```cmake
find_package(fpudirect REQUIRED)                 # or add_subdirectory(fpudirect-cpp)
target_link_libraries(app PRIVATE fpudirect::fpudirect)
```

Or copy `include/fpudirect/` into your project.

## Usage

### Directed operations

```cpp
#include <fpudirect/fpu.hpp>
using namespace fpudirect;

double lo = div_down(1, 3);      // 0.33333333333333331
double hi = div_up(1, 3);        // 0.33333333333333337
```

`add`, `sub`, `mul`, `div` and `sqrt`, each `_down` and `_up`. Results never
depend on the caller's rounding mode and raise no flags.

### Intervals

```cpp
#include <fpudirect/interval.hpp>
auto x = fpudirect::interval::from_decimal("0.1");   // narrowest interval containing 0.1
auto y = sqrt((x + 1.5) * x / 3);
y.lo(); y.hi(); y.width(); y.contains(0.2);
```

Division by an interval containing zero throws `std::domain_error`;
`interval(lo, hi)` with `lo > hi` throws `std::invalid_argument`.

### Flags

```cpp
fpudirect::clear_flags();
for (int i = 0; i < n; ++i) bmi[i] = weight[i] / (height[i] * height[i]);   // results stored
if (fpudirect::error_raised()) reject_batch();
```

Store the results you want to check: at `-O2` both compilers delete an
overflowing operation whose result is unused, and Clang may move a used one
past `fetestexcept`.

### Rounding mode for library code

```cpp
{
    fpudirect::rounding_scope up(fpudirect::rounding::up);
    double r = fpudirect::div(a, b);     // opaque: executed here, in this mode
}                                         // mode restored, even on exceptions
```

### Examples

```bash
./build/example_clearance_bounds   # dose bands under measurement uncertainty
./build/example_flag_monitor       # one flag test for a million records
./build/example_rounding_scope     # cfenv vs fpudirect at -O2, side by side
```

## How it works

```
 layer 1  registers      mxcsr(), set_mxcsr(), x87_control(), x87_status(), rounding_scope
 layer 2  opaque ops     add/sub/mul/div/sqrt: one instruction in "asm volatile" with a memory
                         clobber — executed exactly where written, in the current mode
 layer 3  directed ops   add_down … sqrt_up:
                           AVX512F  → _mm_mul_round_sd(…, _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC)
                           otherwise → ldmxcsr(down); mulsd; ldmxcsr(saved) in one asm block
```

The implementation is chosen once per process with `__builtin_cpu_supports`
(which also checks operating system support). Set `FPUDIRECT_NO_AVX512=1` to
force the SSE2 path; the test suite runs both. Details in
[docs/design.md](docs/design.md).

## What the measurements say

GCC 13.3 and Clang 18.1, Intel Xeon 2.1 GHz with AVX512; see
[docs/results.md](docs/results.md).

| Valid clearance bounds (100,000 patients) | g++ O2 | clang++ O2 | clang++ O2 strict | Ofast |
|---|---|---|---|---|
| `fesetround` + operators | 0.08 % | 0.23 % | 100 % | 0.00 / 0.23 % |
| `#pragma STDC FENV_ACCESS ON` | 0.08 % (ignored) | 100 % | 100 % | rejected by Clang |
| `volatile` temporaries | 27.7 % | 27.7 % | 100 % | 27.7 % |
| opaque asm, AVX512 static, Boost.Interval | **100 %** | **100 %** | **100 %** | **100 %** |

| Other findings | |
|---|---|
| `sin`, `atan` under `FE_DOWNWARD`/`FE_UPWARD` | ignore the mode: 0 % valid bounds |
| `exp`, `pow`, `cbrt` under directed modes | 98.5 %, 98.6 %, 85.0 % valid |
| `feclearexcept` / `fesetround` | 80 ns / 8 ns |
| Interval product: cfenv / opaque / Boost / AVX512 static | 24.7 / 21.0 / 16.2 / **4.8** ns |
| Subnormal operands | 58 × slower; `-Ofast` flushes them to zero |
| `-Ofast` | removes Kahan compensation in both compilers |
| 2021 CKD EPI with ± 0.05 mg/dL creatinine | stage undetermined for 8.9 % of patients |

## Rules for numerical code

1. Compute every directed bound with static rounding, opaque operations or Boost.Interval.
2. Do not rely on `fesetround` + operators, on `FENV_ACCESS` under GCC, on `-frounding-math` under GCC or on `volatile`.
3. If `<cfenv>` must be used, use Clang with the pragma or `-ffp-model=strict`, and test the exact build you ship.
4. Change the mode only through an RAII scope.
5. Clear flags once per batch, store the results that should raise them, read both units.
6. Do not trust `<cmath>` functions other than `sqrt` to honour the rounding mode.
7. Never build clinical code with `-Ofast`.
8. Use `long double` only after checking the x87 precision control field; never use `FSIN`.

## API reference

Namespace `fpudirect`, header `fpudirect/fpu.hpp`:

| Function | Purpose |
|---|---|
| `add_down`, `add_up`, `sub_down`, `sub_up`, `mul_down`, `mul_up`, `div_down`, `div_up`, `sqrt_down`, `sqrt_up` | directed operations |
| `add`, `sub`, `mul`, `div`, `sqrt` | one opaque instruction in the current mode |
| `current_rounding()`, `set_rounding(rounding)`, `rounding_scope` | rounding mode (MXCSR and x87) |
| `flags()`, `clear_flags()`, `error_raised()` | sticky flags of both units |
| `mxcsr()`, `set_mxcsr()`, `x87_control()`, `set_x87_control()`, `x87_status()` | raw registers |
| `set_x87_precision(bits)`, `flush_to_zero_enabled()`, `static_rounding()` | environment |
| `x87_fsin`, `x87_fsqrt` | raw x87 instructions, for study only |

Header `fpudirect/interval.hpp`: class `interval` with `lo`, `hi`, `width`,
`mid`, `contains`, `from_decimal`, `+ - * /`, compound assignment, `sqrt`,
`operator<<`.

## Reproducing the paper

[`paper/`](paper) holds the eight experiment programs exactly as used, the data
generator and the raw results; `paper/run.sh` reruns everything with GCC and
Clang.

## Citing

See [`CITATION.cff`](CITATION.cff):

> C. B. Ndeekor and N. K. Ugwumba. *Reaching the Floating Point Unit from C++:
> Standard Environment Functions, Inline Assembly and AVX512 Static Rounding
> under GCC and Clang, with Guaranteed Bounds for Clinical Formulas.*
> Department of Computer Science, University of Port Harcourt, 2026.

Companion libraries: [fpudirect-fortran](https://github.com/KingsleyTechie/fpudirect-fortran) ·
[fpudirect-java](https://github.com/KingsleyTechie/fpudirect-java) ·
[fpudirect-python](https://github.com/KingsleyTechie/fpudirect-python)

## License

[MIT](LICENSE) © 2026 Clement Barisua Ndeekor and Nnaemeka Kingsley Ugwumba
