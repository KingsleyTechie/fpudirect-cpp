#!/bin/sh
# Rebuilds and reruns every experiment of the paper with GCC and Clang.
# Requires g++, clang++, libquadmath, Boost (headers), python3 with numpy,
# and a Linux x86_64 machine with AVX512F (the programs use -march=native).
set -e
cd "$(dirname "$0")"
mkdir -p build results data
python3 gen_data.py
QI=$(dirname "$(gcc -print-file-name=include/quadmath.h)")
CXXFLAGS="-std=c++20 -march=native -Iinclude"

echo "C1 cost"
for c in g++ clang++; do $c $CXXFLAGS -O2 src/c1_cost.cpp -o build/c1_$c -lquadmath; ./build/c1_$c > results/c1_$c.csv; done

echo "C2 interval bounds in eleven builds (exact check, a few minutes)"
echo "build,cfenv_ops,pragma_ops,volatile_ops,asm_opaque,avx512_static,boost_interval" > results/c2_validity.csv
while IFS='|' read -r tag cxx flags; do
  [ -z "$tag" ] && continue
  $cxx $CXXFLAGS $flags -DUSE_BOOST src/c2_interval.cpp -o build/c2_$tag
  ./build/c2_$tag
  echo "$tag,$(python3 verify_cg.py data/cg.bin results/c2_out.bin)" >> results/c2_validity.csv
done <<'LIST'
gcc_O0|g++|-O0
gcc_O2|g++|-O2
gcc_O3|g++|-O3
gcc_O2_rm|g++|-O2 -frounding-math
gcc_O3_rm|g++|-O3 -frounding-math
gcc_Ofast|g++|-Ofast
clang_O0|clang++|-O0
clang_O2|clang++|-O2
clang_O2_rm|clang++|-O2 -frounding-math
clang_O2_strict|clang++|-O2 -ffp-model=strict
clang_Ofast|clang++|-Ofast -DNO_PRAGMA
LIST

echo "C3 constants, flags and threads"
for spec in "g++ -O0:gO0" "g++ -O2:gO2" "g++ -O2 -frounding-math:gO2_rm" "g++ -Ofast:gOfast" \
            "clang++ -O0:clangO0" "clang++ -O2:clangO2" "clang++ -O2 -frounding-math:clangO2_rm" \
            "clang++ -O2 -ffp-exception-behavior=strict:clangO2_fpexc" "clang++ -O2 -ffp-model=strict:clangO2_strict" \
            "clang++ -Ofast:clangOfast"; do
  cmd=${spec%%:*}; tag=${spec##*:}
  $cmd $CXXFLAGS -pthread src/c3_semantics.cpp -o build/c3_$tag && ./build/c3_$tag 1 > results/c3_$tag.csv
done

echo "C4 precision and x87"
for spec in "g++ -O2:gO2" "g++ -Ofast:gOfast" "clang++ -O2:clangO2" "clang++ -Ofast:clangOfast"; do
  cmd=${spec%%:*}; tag=${spec##*:}
  $cmd $CXXFLAGS -idirafter "$QI" src/c4_precision.cpp -o build/c4_$tag -lquadmath
  if [ "$tag" = gO2 ]; then ./build/c4_$tag 0.1 10000000 x87 > results/c4_$tag.csv; else ./build/c4_$tag 0.1 10000000 > results/c4_$tag.csv; fi
done

echo "C5 cmath under directed rounding"
g++ -std=c++20 -O2 -fext-numeric-literals -Iinclude src/c5_libm.cpp -o build/c5 -lquadmath && ./build/c5 > results/c5_libm.csv
echo "C6 RAII and exceptions"
g++ $CXXFLAGS -O2 src/c6_raii.cpp -o build/c6 && ./build/c6 > results/c6_raii.csv
echo "C7 CKD stage enclosure"
g++ $CXXFLAGS -O2 src/c7_ckd.cpp -o build/c7 -lquadmath && ./build/c7 > results/c7_ckd.csv
echo "C8 subnormal numbers"
g++ $CXXFLAGS -O2 src/c8_subnormal.cpp -o build/c8 && ./build/c8 > results/c8_subnormal.csv
echo "done: results/"
