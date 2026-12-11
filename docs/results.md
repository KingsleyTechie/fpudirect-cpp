# Results of the accompanying paper

Environment: Intel Xeon 2.10 GHz (AVX512F), Ubuntu 24.04, glibc 2.39,
GCC 13.3.0, Clang 18.1.3, Boost 1.83. Raw data: [`paper/results`](../paper/results).

## Valid enclosures of creatinine clearance (%, 100,000 patients)

| Build | cfenv + operators | FENV_ACCESS | volatile | opaque asm | AVX512 static | Boost |
|---|---|---|---|---|---|---|
| g++ O0 | 100 | 100 | 100 | 100 | 100 | 100 |
| g++ O2 / O3 | 0.08 | 0.08 | 27.70 | 100 | 100 | 100 |
| g++ O2 / O3 -frounding-math | 0.08 | 0.08 | 27.70 | 100 | 100 | 100 |
| g++ Ofast | 0.00 | 0.00 | 27.70 | 100 | 100 | 100 |
| clang++ O0 | 100 | 100 | 100 | 100 | 100 | 100 |
| clang++ O2 | 0.23 | 100 | 27.70 | 100 | 100 | 100 |
| clang++ O2 -frounding-math | 100 | 100 | 100 | 100 | 100 | 100 |
| clang++ O2 -ffp-model=strict | 100 | 100 | 100 | 100 | 100 | 100 |
| clang++ Ofast | 0.23 | rejected | 27.70 | 100 | 100 | 100 |

## Constants, flags, threads

| Test | g++ O2 | clang++ O2 | clang++ strict |
|---|---|---|---|
| `1.0/3.0` literal under FE_UPWARD | nearest | nearest | up |
| `1/3` recomputed after returning to nearest | wrong (reused) | wrong (reused) | correct |
| unused overflowing product raises a flag | no | no | yes |
| used overflowing product raises a flag | yes | **no** (moved after the test) | yes |
| new `std::thread` inherits the mode | yes | yes | yes |

## `<cmath>` under FE_DOWNWARD / FE_UPWARD (10^6 arguments)

| Function | valid bounds | down result = up result |
|---|---|---|
| sqrt | 100 % | 0 % |
| log | 99.9998 % | 0 % |
| pow(x, 2.5) | 98.56 % | 1.37 % |
| exp | 98.48 % | 1.46 % |
| cbrt | 85.04 % | 5.61 % |
| sin | 0 % | 100 % |
| atan | 0 % | 100 % |

## Cost at O2 (ns)

| Operation | g++ | clang++ |
|---|---|---|
| fesetround | 7.97 | 7.85 |
| fetestexcept | 2.89 | 2.82 |
| feclearexcept | 80.01 | 76.81 |
| interval product, cfenv | 24.71 | 23.78 |
| interval product, opaque asm | 21.03 | 19.92 |
| interval product, Boost.Interval | 16.18 | 16.30 |
| interval product, AVX512 static | 4.81 | 3.84 |
| multiply and add, subnormal data | 40.7 | |
| same with FTZ and DAZ | 0.67 (result 0) | |

## Precision: 10^7 × 0.1 mL (error in mL)

| Method | g++ O2 | g++ Ofast | clang++ Ofast |
|---|---|---|---|
| double | 1.6e-4 | 4.0e-5 | 1.0e-5 |
| Kahan double | 0 | 4.0e-5 | 1.0e-5 |
| long double (64 bit) | 8.7e-8 | 8.7e-8 | 8.7e-8 |
| long double (53 bit) | 1.6e-4 | 1.6e-4 | 1.6e-4 |
| __float128 | 0 | 0 | 0 |

## Clinical case: 2021 CKD EPI with ± 0.05 mg/dL creatinine

Stage undetermined for 8,943 of 100,000 patients (8.9 %); 30.2 % in stage G3a.
