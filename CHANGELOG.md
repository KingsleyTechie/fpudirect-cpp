# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/).

## [1.0.0] - 2026-12-11

### Added
- `fpudirect/fpu.hpp`: register access (MXCSR, x87 control and status words),
  rounding mode of both units, flags of both units, `rounding_scope` (RAII),
  opaque current mode operations, ten directed operations with run time choice
  between AVX512 static rounding and an SSE2 MXCSR switch, x87 FSIN and FSQRT.
- `fpudirect/interval.hpp`: `interval` with `+ - * /`, `sqrt`, `from_decimal`,
  `width`, `mid`, `contains`, stream output.
- Tests that check every enclosure exactly in `__float128`, for both
  implementations; CI with GCC 12 to 14 and Clang 16 to 18 from `-O0` to `-Ofast`.
- Examples: clearance bounds under measurement uncertainty, batch flag
  monitoring, cfenv compared with fpudirect.
- `paper/`: the eight experiments of the accompanying paper and their raw results.

## Roadmap
- AArch64 support (FPCR and FPSR).
- MSVC support through intrinsics only.
- Directed elementary functions backed by a correctly rounded library.
