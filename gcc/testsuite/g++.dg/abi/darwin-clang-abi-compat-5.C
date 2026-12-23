// Test that a class whose only members are unnamed bit-fields is empty with
// -fclang-abi-compat=4, as in Clang 6 and older.
// { dg-do compile { target { *-*-darwin* && c++11 } } }
// { dg-options "-fclang-abi-compat=4" }

struct E { int : 3; };
struct F : E { char c; };
static_assert (__is_empty (E), "E");
static_assert (sizeof (E) == 1 && sizeof (F) == 1, "F");
