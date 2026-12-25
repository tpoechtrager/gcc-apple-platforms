/* For armv7k, a structure or union with a zero-length array member is no
   homogeneous aggregate, as in Clang.  A member that holds no data is
   ignored.  */
/* { dg-do compile } */
/* { dg-options "-O2 -arch armv7k" } */

struct A { float z[0]; float a, b; };
struct B { struct { int z[0]; } n; float a, b; };
union U { struct { int z[0]; } n; float a; };

/* Passed and returned in r0 and r1.  */
float fa (struct A s) { return s.b; }
struct A ra (void) { struct A s; s.a = 1.0f; s.b = 2.0f; return s; }

/* Homogeneous aggregates.  */
float fb (struct B s) { return s.b; }
struct B rb (void) { struct B s = { {}, 1.0f, 2.0f }; return s; }
float fu (union U s) { return s.a; }

/* { dg-final { scan-assembler {_fa:\n(\t[^\n]*\n)*\tstrd\tr0, r1,} } } */
/* { dg-final { scan-assembler {_ra:\n(\t[^\n]*\n)*\tmov\tr0, #1065353216\n} } } */
/* { dg-final { scan-assembler {_fb:\n(\t[^\n]*\n)*\tvmov.f32\ts0, s1\n} } } */
/* { dg-final { scan-assembler {_rb:\n(\t[^\n]*\n)*\tvmov.f32\ts0, #1.0e\+0\n} } } */
/* { dg-final { scan-assembler {_fu:\n(\t@[^\n]*\n)*\tbx\tlr\n} } } */
