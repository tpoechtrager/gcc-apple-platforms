/* A 16-byte vector of __int128 takes a whole SSE register, also as the member
   of a structure, and a union with it and a longer array takes a ymm
   register, as with Clang.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mavx -fomit-frame-pointer -fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) __int128 v1ti;

struct s { v1ti v; };
union u { v1ti v; double d[4]; };

#define TEST(NAME, TYPE)				\
  extern TYPE g_##NAME;					\
  void take_##NAME (TYPE);				\
  void param_##NAME (TYPE x) { g_##NAME = x; }		\
  TYPE return_##NAME (void) { return g_##NAME; }	\
  void arg_##NAME (void) { take_##NAME (g_##NAME); }

TEST (s, struct s)
TEST (u, union u)

/* Nothing on the stack or behind a hidden pointer, and no register that holds
   the low half only.  */
/* { dg-final { scan-assembler-not {\(%r(sp|bp|di)\)} } } */
/* { dg-final { scan-assembler-not {movq[^\n]*%xmm} } } */
/* { dg-final { scan-assembler-times {%ymm0} 3 } } */
