# Contributing

Thank you for considering a contribution.

## Ground rules

* Every directed result must remain a guaranteed enclosure. A change that could
  weaken that guarantee needs a test that checks it exactly (see
  `tests/test_directed.cpp`, which compares against `__float128`).
* Inline assembly must keep its "memory" clobber and restore MXCSR within the
  same asm block.
* Keep the library header only and free of dependencies.

## Workflow

1. Fork the repository and create a branch from `main`.
2. Build and test in at least two optimisation levels:
   ```bash
   cmake -S . -B build-o0 -DCMAKE_CXX_FLAGS=-O0
   cmake -S . -B build-ofast -DCMAKE_CXX_FLAGS=-Ofast
   cmake --build build-o0 && ctest --test-dir build-o0 --output-on-failure
   cmake --build build-ofast && ctest --test-dir build-ofast --output-on-failure
   ```
3. Update `CHANGELOG.md` under an *Unreleased* heading.
4. Open a pull request that explains the change and how it was tested.

## Style

* C++17, formatted with the provided `.clang-format`.
* AT&T syntax in inline assembly; macros prefixed `FPUDIRECT_`.
* Commit messages in the imperative mood ("Add …", "Fix …").

## Reporting bugs

Use the issue templates. For a wrong enclosure, include the inputs as
hexadecimal bit patterns (`std::printf("%a", x)`) so the case can be
reproduced exactly.
