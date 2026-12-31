// { dg-do run { target c++23 } }
// { dg-require-static-libstdcxx "" }
// { dg-additional-options "-static-libstdc++" }

// A C++23 program must not get the C++20 copies of the <format> templates
// from libstdc++.a, which format "{:?}" and std::float16_t arguments wrong.

#include <format>
#include <stdfloat>
#include <testsuite_hooks.h>

int
main()
{
  VERIFY( std::format("{:?}", "a\tb") == "\"a\\tb\"" );
#ifdef __STDCPP_FLOAT16_T__
  VERIFY( std::format("{}", std::float16_t(1.5)) == "1.5" );
#endif
}
