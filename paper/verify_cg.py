"""Check interval bounds against the exact rational value of the Cockcroft-Gault formula."""
import sys, numpy as np
from fractions import Fraction
n = 100000
inp = np.fromfile(sys.argv[1], '<f8').reshape(3, n)
out = np.fromfile(sys.argv[2], '<f8')
nm = out.size // (2 * n)
lo = out[:n * nm].reshape(nm, n); hi = out[n * nm:].reshape(nm, n)
step = int(sys.argv[3]) if len(sys.argv) > 3 else 1
idx = range(0, n, step)
exact = {i: Fraction(140 - Fraction(inp[0, i])) * Fraction(inp[1, i]) / (72 * Fraction(inp[2, i])) for i in idx}
res = []
for m in range(nm):
    valid = sum(1 for i in idx if Fraction(lo[m, i]) <= exact[i] <= Fraction(hi[m, i]))
    width0 = sum(1 for i in idx if lo[m, i] == hi[m, i])
    res.append((valid / len(idx) * 100, width0 / len(idx) * 100))
print(",".join(f"{v:.2f}/{z:.2f}" for v, z in res))
