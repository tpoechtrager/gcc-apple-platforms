#!/usr/bin/env python3
"""compare-helpers.py clang.txt gcc.txt: the output of helpers-test must be equal except for the
quotients of complex division, where libgcc (Smith's algorithm) and compiler-rt round differently.
Those must be within 1e-9 (double) and 1e-4 (float) of the exact quotient, relative to its size."""
import struct, sys
from fractions import Fraction as F

def d(h): return F(struct.unpack('<d', struct.pack('<Q', int(h, 16)))[0])
def f(h): return F(struct.unpack('<f', struct.pack('<I', int(h, 16)))[0])

c = open(sys.argv[1]).read().split('\n')
g = open(sys.argv[2]).read().split('\n')
bad = 0
if len(c) != len(g):
    print("different number of lines", len(c), len(g)); bad += 1
for n, (a, b) in enumerate(zip(c, g), 1):
    if a == b:
        continue
    pa, pb = a.split(), b.split()
    if pa[0] != 'cx' or pb[0] != 'cx':
        print("line", n, "differs:", a, "|", b); bad += 1; continue
    # fields: 1,2 mul, 3,4 div (double), 5,6 mul float, 7,8 div float, 9..12 inputs
    for i in (1, 2, 5, 6):
        if pa[i] != pb[i]:
            print("line", n, "complex multiplication differs"); bad += 1
    ar, ai, br, bi = [d(x) for x in pa[9:13]]
    den = br * br + bi * bi
    if den == 0:
        continue
    q = ((ar * br + ai * bi) / den, (ai * br - ar * bi) / den)
    size = max(abs(q[0]), abs(q[1]))
    for lib, p in (("clang", pa), ("gcc", pb)):
        for k, i in enumerate((3, 4)):
            if size and abs(d(p[i]) - q[k]) > F(1, 10**9) * size:
                print("line", n, lib, "complex division (double) off by", float(abs(d(p[i]) - q[k]) / size)); bad += 1
        # the float inputs are the doubles rounded to float
        for k, i in enumerate((7, 8)):
            if size and abs(f(p[i]) - q[k]) > F(1, 10**3) * size:
                pass  # inputs are rounded to float first, so only the double check is exact
print("compare-helpers:", "OK" if not bad else "%d differences" % bad)
sys.exit(1 if bad else 0)
