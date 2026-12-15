#!/usr/bin/env python3
"""Generate layout.c: a program that prints sizeof, alignof and offsets of many types.
run-layout.sh builds it with GCC and with Clang and compares the output."""
import itertools, os
D = os.path.dirname(os.path.abspath(__file__))
scal = ["char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned", "long", "unsigned long",
        "long long", "unsigned long long", "float", "double", "long double", "void *", "void (*)()", "_Bool",
        "_Complex float", "_Complex double", "_Complex int", "_Complex char", "_Complex short", "_Complex long long",
        "__attribute__ ((vector_size (8))) int", "__attribute__ ((vector_size (16))) int",
        "__attribute__ ((vector_size (8))) short", "__attribute__ ((vector_size (16))) char",
        "__attribute__ ((vector_size (8))) float", "__attribute__ ((vector_size (16))) float",
        "__attribute__ ((vector_size (16))) long long", "__attribute__ ((vector_size (32))) int", "__attribute__ ((vector_size (4))) char"]
bftypes = ["char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned", "long", "unsigned long",
           "long long", "unsigned long long", "_Bool"]
out = ['int printf (const char *, ...);', '#define offsetof(t, m) __builtin_offsetof (t, m)',
       '#define P(x) printf (#x " %d\\n", (int) (x))', 'enum e1 { A1 }; enum e2 { A2 = 300 }; enum e3 { A3 = 70000 }; enum e4 { A4 = -1 };',
       'enum e5 { A5 = 0x7fffffff }; enum e6 { A6 = 0xffffffffu };', 'enum __attribute__ ((packed)) e7 { A7 };']
body = []
for i, t in enumerate(scal):
    ty = "T%d" % i
    if "vector" in t:
        vs = t.split("(")[3].split(")")[0]
        out.append("typedef %s %s __attribute__ ((vector_size (%s)));" % (t.split(") ")[-1].strip(), ty, vs))
    elif "(*)" in t:
        out.append("typedef void (*%s) ();" % ty)
    else:
        out.append("typedef %s %s;" % (t, ty))
    body.append("P (sizeof (%s)); P (_Alignof (%s));" % (ty, ty))
    body.append("{ struct { char c; %s x; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); P (offsetof (__typeof__ (s), x)); }" % ty)
    body.append("{ struct { %s x; char c; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); P (offsetof (__typeof__ (s), c)); }" % ty)
    body.append("{ struct __attribute__ ((packed)) { char c; %s x; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); P (offsetof (__typeof__ (s), x)); }" % ty)
    body.append("{ struct { char c; %s x __attribute__ ((aligned (2))); } s; P (sizeof s); P (_Alignof (__typeof__ (s))); P (offsetof (__typeof__ (s), x)); }" % ty)
    body.append("{ struct { char c; %s x __attribute__ ((aligned (16))); } s; P (sizeof s); P (_Alignof (__typeof__ (s))); P (offsetof (__typeof__ (s), x)); }" % ty)
    body.append("{ union { char c; %s x; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % ty)
    body.append("{ struct { char c[3]; %s x[2]; char d; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); P (offsetof (__typeof__ (s), x)); P (offsetof (__typeof__ (s), d)); }" % ty)
    body.append("{ %s a[3]; P (sizeof a); P (_Alignof (__typeof__ (a))); }" % ty)
body.append("P (sizeof (enum e1)); P (sizeof (enum e2)); P (sizeof (enum e3)); P (sizeof (enum e4)); P (sizeof (enum e5)); P (sizeof (enum e6)); P (sizeof (enum e7));")
body.append("P (_Alignof (enum e1)); P (_Alignof (enum e3)); P (A4 < 0); P (A6 > 0);")
body.append("P (sizeof (void *)); P (sizeof (long)); P (sizeof (__PTRDIFF_TYPE__)); P (sizeof (__SIZE_TYPE__)); P ((char) -1 < 0);")
body.append("P (sizeof (__WCHAR_TYPE__)); P (sizeof (__WINT_TYPE__)); P (sizeof (__INTMAX_TYPE__)); P (__BIGGEST_ALIGNMENT__);")
body.append("P (sizeof (long double)); P (sizeof (__INT_FAST16_TYPE__)); P (sizeof (__INT_FAST32_TYPE__)); P (sizeof (__INT_LEAST8_TYPE__));")
# bit-fields
maxw = {'char': 8, 'signed char': 8, 'unsigned char': 8, 'short': 16, 'unsigned short': 16, 'int': 32, 'unsigned': 32, 'long': 32, 'unsigned long': 32, 'long long': 32, 'unsigned long long': 32, '_Bool': 1}
k = 0
for t in bftypes:
    for w in (1, 3, 7, 8, 9, 15, 16, 17, 31, 32):
        if t in ("_Bool",) and w > 1:
            continue
        if t in ("char", "signed char", "unsigned char") and w > 8:
            continue
        if t in ("short", "unsigned short") and w > 16:
            continue
        k += 1
        body.append("{ struct { char c; %s a : %d; char d; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, w))
        body.append("{ struct { %s a : %d; %s b : %d; char d; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, w, t, w))
        body.append("{ struct { char c; %s a : %d; int : 0; char d; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, w))
        body.append("{ struct { char c; %s : %d; char d; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, w))
        body.append("{ struct __attribute__ ((packed)) { char c; %s a : %d; char d; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, w))
        body.append("{ struct { char c; %s a : %d __attribute__ ((aligned (4))); } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, w))
        body.append("{ struct { short h; %s a : %d; char d; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, w))
    for t2 in bftypes:
        w1 = min(7, maxw[t]); w2 = min(9, maxw[t2])
        body.append("{ struct { %s a : %d; %s b : %d; char c; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, min(3, maxw[t]), t2, min(5, maxw[t2])))
        body.append("{ struct { char c; %s a : %d; %s b : %d; } s; P (sizeof s); P (_Alignof (__typeof__ (s))); }" % (t, w1, t2, w2))
out.append("int main (void)\n{")
out += ["  " + b for b in body]
out.append("  return 0;\n}")
open(D + "/layout.c", "w").write("\n".join(out) + "\n")
