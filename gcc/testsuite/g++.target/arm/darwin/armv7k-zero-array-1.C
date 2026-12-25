// As Clang, for armv7k: a structure with a zero-length array member is no
// homogeneous aggregate, but an empty member or base does not count.
// { dg-do compile }
// { dg-options "-O2 -arch armv7k" }

struct E {};
struct Z { float z[0]; };
struct A { float z[0]; float a, b; };
struct F : Z { float a, b; };
struct G { Z m; float a, b; };
struct D { [[no_unique_address]] E e; float a, b; };

extern "C" {
// Passed and returned in r0 and r1.
float fa (A s) { return s.b; }
A ra () { A s; s.a = 1.0f; s.b = 2.0f; return s; }

// Homogeneous aggregates.
float ff (F s) { return s.b; }
float fg (G s) { return s.b; }
float fd (D s) { return s.b; }
}

// { dg-prune-output "note: parameter passing" }
// { dg-final { scan-assembler {_fa:\n([\tL][^\n]*\n)*\tstrd\tr0, r1,} } }
// { dg-final { scan-assembler {_ra:\n([\tL][^\n]*\n)*\tmov\tr0, #1065353216\n} } }
// { dg-final { scan-assembler {_ff:\n([\tL][^\n]*\n)*\tvmov.f32\ts0, s1\n} } }
// { dg-final { scan-assembler {_fg:\n([\tL][^\n]*\n)*\tvmov.f32\ts0, s1\n} } }
// { dg-final { scan-assembler {_fd:\n([\tL][^\n]*\n)*\tvmov.f32\ts0, s1\n} } }
