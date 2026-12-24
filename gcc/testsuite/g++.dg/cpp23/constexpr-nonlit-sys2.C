// The same is still an error outside system headers, and so is a static
// variable that is not constexpr inside them.
// { dg-do compile { target { c++14 && c++20_down } } }
// { dg-options "" }

#include "constexpr-nonlit-sys2.h"

// { dg-regexp "\[^\n\]*sys2.h:\[0-9\]+:\[0-9\]+: error: 'a' defined 'static' in 'constexpr' function\[^\n\]*" }

constexpr int
user_static (int i)
{
  static constexpr int a[] = { 1, 2 };	// { dg-error "defined 'static' in 'constexpr' function" }
  return a[i];
}
