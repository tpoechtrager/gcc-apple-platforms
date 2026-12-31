// -Wsystem-headers shows the specializations of system headers, as in Clang.
// { dg-do compile { target c++11 } }
// { dg-options "-Wsystem-headers" }

#include "attr-no_specializations-system2.h"

// { dg-error "cannot be specialized" "" { target *-*-* } 0 }
// { dg-message "declared 'clang::no_specializations' here" "" { target *-*-* } 0 }
