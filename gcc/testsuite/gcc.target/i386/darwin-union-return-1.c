/* Clang for i386 Darwin returns a union that holds a single floating-point
   value as that value: float and double in st(0), _Float16 and __bf16 in
   %xmm0.  */
/* { dg-do run { target { *-*-darwin* && ia32 } } } */
/* { dg-options "-O2 -msse2" } */

union uf { float f; };
union ud { double d; int : 3; };
union uu { union { float a[1]; } u; };
struct su { union { double d; } u; };
union uh { _Float16 h; };
struct sb { union { __bf16 b; } u; };

#define PAIR(N, T, V, MEMBER, VALUE)				\
  __attribute__ ((noipa)) V plain_##N (void) { return VALUE; }	\
  __attribute__ ((noipa)) T make_##N (void)			\
  { T t; t.MEMBER = VALUE; return t; }				\
  static void							\
  check_##N (void)						\
  {								\
    V (*volatile as_value) (void) = (V (*) (void)) make_##N;	\
    T (*volatile as_union) (void) = (T (*) (void)) plain_##N;	\
    if (as_value () != VALUE)					\
      __builtin_abort ();					\
    if (as_union ().MEMBER != VALUE)				\
      __builtin_abort ();					\
  }

PAIR (uf, union uf, float, f, 1.5f)
PAIR (ud, union ud, double, d, 2.5)
PAIR (uu, union uu, float, u.a[0], 3.5f)
PAIR (su, struct su, double, u.d, 4.5)
PAIR (uh, union uh, _Float16, h, 5.5f16)
PAIR (sb, struct sb, __bf16, u.b, (__bf16) 6.5f)

int
main (void)
{
  /* More often than the x87 stack has registers.  */
  for (int i = 0; i < 20; i++)
    {
      check_uf ();
      check_ud ();
      check_uu ();
      check_su ();
      check_uh ();
      check_sb ();
      /* A value that is not used must leave the stack.  */
      make_uf ();
      make_ud ();
    }
  return 0;
}
