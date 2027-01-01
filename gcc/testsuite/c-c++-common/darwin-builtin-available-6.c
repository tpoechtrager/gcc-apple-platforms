/* A check is no constant expression, even if it is always true, as in
   Clang.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "" } */

int a = __builtin_available (*); /* { dg-error "not constant" "" { target c } } */
enum { E = __builtin_available (macOS 1, *) }; /* { dg-error "not an integer constant" "" { target c } } */
/* { dg-error "call to non-.constexpr. function" "" { target c++ } .-1 } */
/* { dg-prune-output "enumerator value for .E. is not an integer constant" } */
