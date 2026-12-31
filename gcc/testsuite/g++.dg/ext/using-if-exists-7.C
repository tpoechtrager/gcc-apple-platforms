// { dg-do compile { target c++11 } }
// { dg-options "-pedantic-errors -Wattributes" }

namespace NS {}

using NS::a __attribute__((using_if_exists));
__attribute__((using_if_exists)) using NS::b;
using NS::c [[clang::using_if_exists]];	// { dg-error "ISO C\\+\\+ does not allow attributes on a using-declaration" }
[[clang::using_if_exists]] using NS::d;	// { dg-error "ISO C\\+\\+ does not allow attributes on a using-declaration" }
