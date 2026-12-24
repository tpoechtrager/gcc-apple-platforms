/* An empty class is not passed on arm64 Darwin, in Objective-C++ as in C++
   (g++.target/aarch64/darwin/empty-class-1.C): the next argument goes in w1,
   as with Clang.  */
/* { dg-do compile { target aarch64*-*-darwin* } } */
/* { dg-options "-O2" } */

struct B {};

__attribute__ ((noipa)) int f (int o, B x, int p) { return p; }

int g () { return f (1, B (), 2) + 1; }

/* { dg-final { scan-assembler "\tmov\tw0, w1\n" } } */
/* { dg-final { scan-assembler "\tmov\tw1, 2\n" } } */
/* { dg-final { scan-assembler-not "\tmov\tw2, 2\n" } } */
