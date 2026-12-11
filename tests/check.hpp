// check.hpp  Minimal test helpers: no external framework is needed.
// SPDX-License-Identifier: MIT
#pragma once
#include <cstdio>

namespace check {
inline int run = 0, failed = 0;
inline void expect(bool ok, const char* what, const char* file, int line) {
    ++run;
    if (!ok) {
        ++failed;
        std::printf("FAIL %s:%d: %s\n", file, line, what);
    }
}
inline int summary(const char* name) {
    std::printf("%s: %d checks, %d failed\n", name, run, failed);
    return failed == 0 ? 0 : 1;
}
}  // namespace check

#define EXPECT(cond) ::check::expect((cond), #cond, __FILE__, __LINE__)
