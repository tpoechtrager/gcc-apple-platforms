
// { dg-do compile { target c++11 } }

// Every overload of std::llrint and std::llround must be callable, also on a
// target where <math.h> declares them only outside of strict ISO mode and
// _GLIBCXX_NO_C99_ROUNDING_FUNCS is defined.

#include <math.h>
#include <cmath>

long long
test01(double d, float f, long double l, int i)
{
  return std::llrint(d) + std::llrint(f) + std::llrint(l) + std::llrint(i)
    + std::llround(d) + std::llround(f) + std::llround(l) + std::llround(i);
}

long long
test02(double d, float f, long double l)
{
  return std::llrintf(f) + std::llrintl(l)
    + std::llroundf(f) + std::llroundl(l);
}
