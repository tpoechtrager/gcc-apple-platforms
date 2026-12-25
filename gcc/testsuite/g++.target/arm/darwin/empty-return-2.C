// As empty-return-1.C, which -fclang-abi-compat=4 does not change.
// armv7k has a different ABI, which this code does not touch.
// { dg-do compile { target { c++20 && { ! armv7k*-*-darwin* } } } }
// { dg-options "-O2 -arch armv7 -fclang-abi-compat=4" }

struct E {};
struct F {};

struct B { E a, b; };
struct AR { E a[2]; };
struct NUB { [[no_unique_address]] B a; };
struct NUA { [[no_unique_address]] E a[2]; };
struct UB { union { E a; }; union { E b; }; };

struct D : E {};
struct NU { [[no_unique_address]] E a; [[no_unique_address]] F b; };
struct DNUb { [[no_unique_address]] E a; };
struct DNU : DNUb {};
struct BFb { int : 3; };
struct BF : BFb {};
struct LBFb { int : 3; int : 30; };
struct LBF : LBFb {};
struct DAR : AR {};
union U { E a; };

#define F_(T) extern "C" T f##T (int x, int *p) { *p = x; return T (); }

// The result address is in r0.
F_ (B) F_ (AR) F_ (NUB) F_ (NUA) F_ (UB)

// No result address.
F_ (D) F_ (NU) F_ (DNU) F_ (BF) F_ (LBF) F_ (DAR) F_ (U)

// { dg-final { scan-assembler-times {\tstr\tr1, \[r2\]} 5 } }
// The other functions store through r1 or, for one of them with armv6, r2.
// { dg-final { scan-assembler-times {\tstr\tr[0-9], \[r[12]\]} 12 } }
