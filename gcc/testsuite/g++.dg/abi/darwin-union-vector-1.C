// Test the classes of x86_64 for base classes of more than 16 bytes, as Clang
// has them.  A base class that is not empty has to fill the register by itself,
// and a union in it can have an array.
// { dg-do compile { target { { { i?86-*-darwin* x86_64-*-darwin* } && lp64 } && c++11 } } }
// { dg-options "-O2 -mavx -fomit-frame-pointer" }

typedef __attribute__ ((vector_size (16))) double v2d;
typedef __attribute__ ((vector_size (32))) double v4d;

union U { v4d v; double d[4]; };
struct B1 { U u; };
struct D1 : B1 { };
struct E { };
struct D2 : E { U u; };
struct B3 { v2d v; };
struct alignas (32) D3 : B3 { };

D1 g1;
D2 g2;
D3 g3;

D1 return1 () { return g1; }
D2 return2 () { return g2; }
D3 return3 () { return g3; }

// D3 is returned through the pointer in rdi, the others in ymm0.
// { dg-final { scan-assembler-times {movq\t%rdi, %rax} 1 } }

// { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } }
