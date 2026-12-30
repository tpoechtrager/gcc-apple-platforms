/* Clang passes and returns a union with a 256-bit vector in a ymm register
   also if another member is an array of more than 16 bytes, which it gives
   no class.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mavx -fomit-frame-pointer" } */

typedef __attribute__ ((vector_size (16))) double v2d;
typedef __attribute__ ((vector_size (32))) double v4d;

union d4 { v4d v; double d[4]; };
union i8 { v4d v; int i[8]; };
union d3 { v4d v; double d[3]; };
union x { v4d v; double x; };
union wide { v2d v; double d[4]; };
union in_union { v4d v; union d4 u; };
struct in_struct { union d4 u; };

#define TEST(NAME, TYPE)				\
  extern TYPE g_##NAME;					\
  void take_##NAME (TYPE);				\
  v4d param_##NAME (TYPE x) { return *(v4d *) &x; }	\
  TYPE return_##NAME (void) { return g_##NAME; }	\
  void arg_##NAME (void) { take_##NAME (g_##NAME); }

TEST (d4, union d4)
TEST (i8, union i8)
TEST (d3, union d3)
TEST (x, union x)
TEST (wide, union wide)
TEST (in_union, union in_union)
TEST (in_struct, struct in_struct)

/* { dg-final { scan-assembler-not {\(%r(sp|bp|di)\)} } } */

/* { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } } */
