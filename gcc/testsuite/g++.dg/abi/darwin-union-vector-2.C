// Test that -fclang-abi-compat=4 returns a class with a base class of 16 bytes
// in a ymm register, as Clang 4 does.
// { dg-do compile { target { { { i?86-*-darwin* x86_64-*-darwin* } && lp64 } && c++11 } } }
// { dg-options "-O2 -mavx -fomit-frame-pointer -fclang-abi-compat=4" }

typedef __attribute__ ((vector_size (16))) double v2d;

struct B { v2d v; };
struct alignas (32) D : B { };

D g;

D return1 () { return g; }

// { dg-final { scan-assembler-not {movq\t%rdi, %rax} } }
