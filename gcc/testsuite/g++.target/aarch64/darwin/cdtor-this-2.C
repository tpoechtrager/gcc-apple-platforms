// Test that constructors and complete and base destructors return THIS on
// arm64_32 Darwin.  Clang does this on every Apple arm64 target, and a caller
// that Clang compiled uses the result as THIS for the next member.  The
// functions call ext last, so without the return they would tail call it and
// leave something else in the result register.
// { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O2 -fno-exceptions -mabi=ilp32" }

extern void ext (void);
struct N { int n; N (); ~N (); };
N::N () : n (4) { ext (); }
N::~N () { ext (); }
struct V { int v; V (); };
struct D : virtual V { D (); ~D (); };
D::D () { ext (); }
D::~D () { ext (); }

// { dg-final { scan-assembler-not {\tb\t__Z3extv} } }
// { dg-final { scan-assembler-times {bl\t__Z3extv\n\t(mov\tx0, x[0-9]+|ldr\tx0, \[x29, [0-9]+\]|uxtw\tx0, w[0-9]+)\n} 8 } }
