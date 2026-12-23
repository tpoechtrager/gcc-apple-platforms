/* Which structures i386 returns in memory, as Clang does.  */
/* { dg-do compile { target { *-*-darwin* && ia32 } } } */
/* { dg-options "-O2 -std=c23 -fomit-frame-pointer" } */
/* A, B, C, D, E, V, At, N, W and Fam are returned in memory.  */
/* { dg-final { scan-assembler-times {ret\t\$4} 10 } } */

struct A { _BitInt(8) x; };
struct B { _BitInt(32) x; };
struct C { _BitInt(63) x; };
struct D { _BitInt(16) x, y; };
struct E { struct A a[2]; };
typedef int v2si __attribute__ ((vector_size (8)));
struct V { v2si v; };
struct At { _Atomic int x; };
struct N { char c[3]; };
struct W { struct N n; char d; };
union UF { float f; int i; };
union UD { double d; long long l; };
struct SU { union UF u; };
union UA { float f[1]; int i; };
struct Fam { int n; char d[]; };
typedef char v4qi __attribute__ ((vector_size (4)));
struct Q { v4qi v; };
struct Z { int a, b; };
#define R(n, T) T r_##n (T *p) { return *p; }
R(A, struct A) R(B, struct B) R(C, struct C) R(D, struct D) R(E, struct E)
R(V, struct V) R(At, struct At) R(N, struct N) R(W, struct W)
R(UF, union UF) R(UD, union UD) R(SU, struct SU) R(UA, union UA)
R(Fam, struct Fam) R(Q, struct Q) R(Z, struct Z)
_Complex float cf (_Complex float *p) { return *p; }
