// Test that a variadic function returns a class of std::decimal like the
// decimal type that it stands for.
// { dg-do compile { target ilp32 } }
// { dg-options "-O2" }

#include <decimal/decimal>

std::decimal::decimal32
f (std::decimal::decimal32 *p, ...)
{
  return *p;
}

// { dg-final { scan-assembler {ldr\ts0, \[x0\]} } }
