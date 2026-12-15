#!/usr/bin/env python3
"""Generate sr-types.h, sr-callee.c and sr-caller.c: structs of many kinds as arguments and
results, mixed between compilers.  Run: gen-structs.py (writes into this directory)."""
import os, re
D = os.path.dirname(os.path.abspath(__file__))
# name, type definition (typedef name K_<name>), fill statements using x and seed s
kinds = [
 ("c1", "struct { char a; }", "x.a = s;"),
 ("c2", "struct { char a, b; }", "x.a = s; x.b = s + 1;"),
 ("c3", "struct { char a, b, c; }", "x.a = s; x.b = s + 1; x.c = s + 2;"),
 ("c4", "struct { char a, b, c, d; }", "x.a = s; x.b = s + 1; x.c = s + 2; x.d = s + 3;"),
 ("c5", "struct { char a[5]; }", "int i; for (i = 0; i < 5; i++) x.a[i] = s + i;"),
 ("h1", "struct { short a; }", "x.a = s * 300;"),
 ("h2", "struct { short a, b; }", "x.a = s * 300; x.b = -s * 7;"),
 ("h3", "struct { short a[3]; }", "x.a[0] = s; x.a[1] = -s; x.a[2] = s * 1000;"),
 ("i1", "struct { int a; }", "x.a = s * 100003;"),
 ("i2", "struct { int a, b; }", "x.a = s * 100003; x.b = ~s;"),
 ("i3", "struct { int a, b, c; }", "x.a = s; x.b = -s; x.c = s * 77777;"),
 ("i4", "struct { int a, b, c, d; }", "x.a = s; x.b = -s; x.c = s * 77777; x.d = ~s;"),
 ("i5", "struct { int a[5]; }", "int i; for (i = 0; i < 5; i++) x.a[i] = s * (i + 1);"),
 ("ll", "struct { long long a; }", "x.a = (long long) s * 0x100000001LL;"),
 ("llc", "struct { char c; long long a; }", "x.c = s; x.a = (long long) s * 0x100000001LL;"),
 ("f1", "struct { float a; }", "x.a = s * 0.5f;"),
 ("f2", "struct { float a, b; }", "x.a = s * 0.5f; x.b = -s * 0.25f;"),
 ("f4", "struct { float a, b, c, d; }", "x.a = s * 0.5f; x.b = -s * 0.25f; x.c = s; x.d = 1.0f;"),
 ("d1", "struct { double a; }", "x.a = s * 0.125;"),
 ("d2", "struct { double a, b; }", "x.a = s * 0.125; x.b = -s * 1.5;"),
 ("cd", "struct { char c; double d; }", "x.c = s; x.d = s * 0.125;"),
 ("fi", "struct { float f; int i; }", "x.f = s * 0.5f; x.i = s;"),
 ("ci", "struct { char c; int i; }", "x.c = s; x.i = s * 1000;"),
 ("cs", "struct { char c; short h; }", "x.c = s; x.h = s * 1000;"),
 ("csc", "struct { char c; short h; char d; }", "x.c = s; x.h = s * 1000; x.d = -s;"),
 ("bf1", "struct { int a : 3; int b : 5; }", "x.a = s; x.b = s * 3;"),
 ("bf2", "struct { char a : 3; char b : 5; }", "x.a = s; x.b = s * 3;"),
 ("bf3", "struct { unsigned a : 12; unsigned b : 20; }", "x.a = s * 100; x.b = s * 10000;"),
 ("bf4", "struct { char c; int a : 9; int : 0; char d; }", "x.c = s; x.a = -s; x.d = s + 5;"),
 ("bf5", "struct { long long a : 40; int b : 3; }", "x.a = (long long) s << 30; x.b = s;"),
 ("bf6", "struct { short a : 7; short b : 7; short c : 7; }", "x.a = s; x.b = -s; x.c = s * 2;"),
 ("un1", "union { char c; int i; }", "x.i = s * 1000;"),
 ("un2", "union { float f; int i; }", "x.f = s * 0.5f;"),
 ("un3", "union { double d; char c[3]; }", "x.d = s * 0.125;"),
 ("nest1", "struct { struct { char a; } x; char b; }", "x.x.a = s; x.b = s + 1;"),
 ("nest2", "struct { struct { float a; } x; float b; }", "x.x.a = s; x.b = s + 1;"),
 ("nest3", "struct { struct { char a; char b; } x[2]; }", "x.x[0].a = s; x.x[0].b = s + 1; x.x[1].a = s + 2; x.x[1].b = s + 3;"),
 ("ptr", "struct { void *p; }", "x.p = (void *) (long) (s * 4);"),
 ("pk1", "struct __attribute__ ((packed)) { char c; int i; }", "x.c = s; x.i = s * 1000;"),
 ("pk2", "struct __attribute__ ((packed)) { char c; double d; }", "x.c = s; x.d = s * 0.125;"),
 ("al1", "struct { char c; } __attribute__ ((aligned (8)))", "x.c = s;"),
 ("al2", "struct { int i; } __attribute__ ((aligned (16)))", "x.i = s * 1000;"),
 ("cf", "_Complex float", "__real__ x = s * 0.5f; __imag__ x = -s;"),
 ("cdd", "_Complex double", "__real__ x = s * 0.5; __imag__ x = -s;"),
 ("ci_", "_Complex int", "__real__ x = s; __imag__ x = -s * 1000;"),
 ("cc", "_Complex char", "__real__ x = s; __imag__ x = -s;"),
 ("cs_", "_Complex short", "__real__ x = s; __imag__ x = -s * 300;"),
 ("cll", "_Complex long long", "__real__ x = s * 0x100000001LL; __imag__ x = -s;"),

 ("en1", "struct { enum Q e; }", "x.e = (enum Q) (s & 3);"),
 ("en2", "struct { enum Q e : 5; }", "x.e = (enum Q) (s & 3);"),
 ("en3", "union { enum Q e; int i; }", "x.i = s & 3;"),
 ("en4", "struct { struct { enum Q e; } x; }", "x.x.e = (enum Q) (s & 3);"),
 ("en5", "struct { enum QS e; }", "x.e = s & 1 ? QS1 : QS0;"),
 ("en6", "struct { enum Q e; char c; }", "x.e = (enum Q) (s & 3); x.c = s;"),
 ("en7", "union { char c; enum Q e : 3; }", "x.c = s & 3;"),
 ("en8", "union { int a : 3; enum Q e : 2; }", "x.a = s & 3;"),
 ("ecc", "struct { _Complex char z; }", "__real__ x.z = s; __imag__ x.z = -s;"),
 ("ecs", "struct { _Complex short z; }", "__real__ x.z = s; __imag__ x.z = -s * 300;"),
 ("ecf", "struct { _Complex float z; }", "__real__ x.z = s; __imag__ x.z = -s;"),
 ("ar1", "struct { char a[1]; }", "x.a[0] = s;"),
 ("ar4", "struct { char a[4]; }", "int i; for (i = 0; i < 4; i++) x.a[i] = s + i;"),
 ("nst5", "struct { struct { char a; } x; }", "x.x.a = s;"),
 ("nst6", "struct { struct { } e; char c; }", "x.c = s;"),
 ("nst7", "struct { char c; struct { } e; }", "x.c = s;"),
 ("nst8", "struct { struct { int a : 3; } x; }", "x.x.a = s;"),
 ("nst9", "struct { struct { char a; char b; } x; }", "x.x.a = s; x.x.b = 2;"),
 ("zw1", "struct { int : 0; int a; }", "x.a = s;"),
 ("zw2", "struct { char a; int : 0; }", "x.a = s;"),
 ("zw3", "struct { int a : 3; char c; }", "x.a = s; x.c = 5;"),
 ("zw4", "struct { char c; int a : 3; }", "x.c = 5; x.a = s;"),
 ("zw5", "struct { char c; int a : 3; int b : 4; }", "x.c = 5; x.a = s; x.b = 2;"),
 ("zw6", "struct { int a : 3; int b : 4; }", "x.a = s; x.b = 2;"),
 ("pt1", "struct { int *p; }", "x.p = (int *) (long) (s * 4);"),
 ("pt2", "struct { fnp f; }", "x.f = (fnp) (long) (s * 4);"),
 ("pt3", "struct { void *p; int : 0; }", "x.p = (void *) (long) (s * 4);"),
 ("bo1", "struct { _Bool b; }", "x.b = s & 1;"),
 ("bo2", "struct { _Bool b : 1; }", "x.b = s & 1;"),
 ("un4", "union { char c; short h; int i; void *p; }", "x.i = s * 5;"),
 ("un5", "union { char c; float f; }", "x.f = s;"),
 ("un6", "union { char c[2]; short h; }", "x.h = s * 5;"),
 ("un7", "union { char c; _Complex char z; }", "x.c = s;"),
 ("un8", "union { struct { char a; } a; int b; }", "x.b = s * 5;"),
 ("un9", "union { struct { char a; char b; } a; int b; }", "x.b = s * 5;"),
 ("ll2", "struct { long long l : 20; }", "x.l = s;"),
 ("ll3", "struct { char c; long long l; }", "x.c = s; x.l = s;"),
 ("fl1", "struct { float f; }", "x.f = s;"),
 ("db1", "struct { double d; }", "x.d = s;"),
 ("ch3", "struct { char a; char b; char c; }", "x.a = s; x.b = 1; x.c = 2;"),
 ("sh2", "struct { short a; short b; }", "x.a = s; x.b = 1;"),
 ("sh1", "struct { short a; }", "x.a = s;"),
 ("em1", "struct { struct { } a; struct { } b; }", ""),
 ("em2", "struct { int : 0; }", ""),
 ("em3", "struct { struct { } a; int : 0; }", ""),
 ("em4", "union { }", ""),
 ("em5", "struct { struct { } a; struct { struct { } b; } c; }", ""),
 ("em6", "struct { char a[0]; }", ""),
 ("em7", "struct { long long : 0; }", ""),
 ("em8", "struct { struct { } a; char c; }", "x.c = s;"),
 ("ev", "struct { }", ""),
 ("v8", "struct { int __attribute__ ((vector_size (8))) v; }", "x.v[0] = s; x.v[1] = -s;"),
 ("v16", "struct { int __attribute__ ((vector_size (16))) v; }", "x.v[0] = s; x.v[1] = -s; x.v[2] = s * 3; x.v[3] = 4;"),
]
types = "/* Generated by gen-structs.py.  */\n#include <string.h>\nenum Q { Q0, Q1, Q2, Q3 };\nenum QS { QS0 = -1, QS1 = 1 };\ntypedef void (*fnp) (void);\n"
for n, t, f in kinds:
    types += "typedef %s K_%s;\n" % (t, n)
types += "\n"
def eqfn(n, f):
    body = re.sub(r'((?:__real__ |__imag__ )?x(?:\.\w+|\[[^\]]*\])*)\s*=[^;]*;',
                  lambda m: 'if (%s != %s) r = 0;' % (re.sub(r'^((?:__real__ |__imag__ )?)x', r'\1a', m.group(1)), re.sub(r'^((?:__real__ |__imag__ )?)x', r'\1b', m.group(1))), f)
    return "static inline int eq_%s (K_%s a, K_%s b) { int r = 1; %s return r; }\n" % (n, n, n, body)
types += """
/* armv7k and arm64_32 may return structures with unspecified padding: compare
   the members initialized by make_* rather than their object representations. */
#if defined(__ARM_ARCH_7K__) || defined(__ARM64_ARCH_8_32__)
#define CMPO(n, a, b) (!eq_##n (a, b))
#else
#define CMPO(n, a, b) memcmp (&(a), &(b), sizeof (a))
#endif
"""
for n, t, f in kinds:
    types += eqfn(n, f)
for n, t, f in kinds:
    types += "static inline K_%s make_%s (int s)\n{\n  K_%s x;\n  memset (&x, 0, sizeof x);\n  %s\n  return x;\n}\n" % (n, n, n, f)
open(D + "/sr-types.h", "w").write(types)
callee = '#include "sr-types.h"\n#define N __attribute__ ((noinline))\nint printf (const char *, ...);\n'
caller = '#include "sr-types.h"\nint printf (const char *, ...);\nstatic int bad;\n'
caller += "#define CK(NAME, A, B) do { K_##NAME a_ = (A), b_ = (B); if (CMPO (NAME, a_, b_)) { printf (\"%s differs: %s\\n\", #NAME, #A); bad++; } } while (0)\n"
caller += "#define CKI(NAME, E) do { if (E) { printf (\"%s: %s\\n\", #NAME, #E); bad++; } } while (0)\n"
main = "int main (void)\n{\n  int s;\n  for (s = 1; s < 40; s += 7)\n    {\n"
for n, t, f in kinds:
    callee += ("N K_{n} ret_{n} (int s) {{ return make_{n} (s); }}\n"
               "N K_{n} pass_{n} (K_{n} x) {{ return x; }}\n"
               "N int arg_{n} (K_{n} x, int s) {{ K_{n} y = make_{n} (s); return CMPO ({n}, x, y) != 0; }}\n"
               "N int stk_{n} (int a, int b, int c, int d, K_{n} x, int e, int s) {{ K_{n} y = make_{n} (s); return a + b + c + d + e != 15 || CMPO ({n}, x, y) != 0; }}\n"
               "N int two_{n} (K_{n} x, K_{n} y, int s) {{ K_{n} z = make_{n} (s); K_{n} w = make_{n} (s + 1); return CMPO ({n}, x, z) != 0 || CMPO ({n}, y, w) != 0; }}\n"
               "N double dbl_{n} (double d, K_{n} x, double e, int s) {{ K_{n} y = make_{n} (s); return CMPO ({n}, x, y) != 0 ? -1.0 : d + e; }}\n"
               ).format(n=n)
    caller += ("extern K_{n} ret_{n} (int); extern K_{n} pass_{n} (K_{n}); extern int arg_{n} (K_{n}, int);\n"
               "extern int stk_{n} (int, int, int, int, K_{n}, int, int); extern int two_{n} (K_{n}, K_{n}, int);\n"
               "extern double dbl_{n} (double, K_{n}, double, int);\n").format(n=n)
    main += ("      CK ({n}, ret_{n} (s), make_{n} (s));\n"
             "      CK ({n}, pass_{n} (make_{n} (s)), make_{n} (s));\n"
             "      CKI ({n}, arg_{n} (make_{n} (s), s));\n"
             "      CKI ({n}, stk_{n} (1, 2, 3, 4, make_{n} (s), 5, s));\n"
             "      CKI ({n}, two_{n} (make_{n} (s), make_{n} (s + 1), s));\n"
             "      CKI ({n}, dbl_{n} (1.5, make_{n} (s), 2.25, s) != 3.75);\n").format(n=n)
main += "    }\n  return bad != 0;\n}\n"
open(D + "/sr-callee.c", "w").write(callee)
open(D + "/sr-caller.c", "w").write(caller + main)
