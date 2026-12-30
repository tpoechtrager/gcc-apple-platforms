/* Clang passes and returns these unions in a zmm register.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mavx512f -fomit-frame-pointer" } */

typedef __attribute__ ((vector_size (32))) double v4d;
typedef __attribute__ ((vector_size (64))) double v8d;

union d8 { v8d v; double d[8]; };
union d6 { v8d v; double d[6]; };
union halves { v8d v; v4d h[2]; };
union wide { v4d v; double d[8]; };
struct in_struct { union d8 u; };

#define TEST(NAME, TYPE)				\
  extern TYPE g_##NAME;					\
  void take_##NAME (TYPE);				\
  v8d param_##NAME (TYPE x) { return *(v8d *) &x; }	\
  TYPE return_##NAME (void) { return g_##NAME; }	\
  void arg_##NAME (void) { take_##NAME (g_##NAME); }

TEST (d8, union d8)
TEST (d6, union d6)
TEST (halves, union halves)
TEST (wide, union wide)
TEST (in_struct, struct in_struct)

/* { dg-final { scan-assembler-not {\(%r(sp|bp|di)\)} } } */

/* { dg-additional-options "-fclang-abi-compat=latest" { target *-*-darwin* } } */
