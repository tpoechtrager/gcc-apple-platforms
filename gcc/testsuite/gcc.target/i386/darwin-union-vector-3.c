/* Clang 4 passes and returns a union in a register if an array is as large
   as the union, since it gives the array no class.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mavx512f -fomit-frame-pointer -fclang-abi-compat=4" } */

typedef __attribute__ ((vector_size (32))) double v4d;
typedef __attribute__ ((vector_size (64))) double v8d;

union d4 { v4d v; double d[4]; };
union i8 { v4d v; int i[8]; };
union d8 { v8d v; double d[8]; };
union halves { v8d v; v4d h[2]; };
struct in_struct { union d4 u; };

#define TEST(NAME, TYPE)				\
  extern TYPE g_##NAME;					\
  void take_##NAME (TYPE);				\
  TYPE return_##NAME (void) { return g_##NAME; }	\
  void arg_##NAME (void) { take_##NAME (g_##NAME); }

TEST (d4, union d4)
TEST (i8, union i8)
TEST (d8, union d8)
TEST (halves, union halves)
TEST (in_struct, struct in_struct)

/* { dg-final { scan-assembler-not {\(%r(sp|bp|di)\)} } } */
