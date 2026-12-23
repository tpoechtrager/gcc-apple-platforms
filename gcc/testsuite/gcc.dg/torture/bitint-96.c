/* { dg-do run { target { bitint && { i?86-*-* x86_64-*-* aarch64*-*-* } } } } */
/* { dg-options "-std=c23" } */

/* The padding bits of a _BitInt in a structure need not be extended on
   these targets.  Others, such as arm, require them to be extended.  */

#define SEXT(x, n) ((long long) ((unsigned long long) (x) << (64 - (n))) >> (64 - (n)))
#define ZEXT(x, n) ((x) & (~0ULL >> (64 - (n))))

#define T(n)								\
  struct S##n { _BitInt(n) m; };					\
  struct U##n { unsigned _BitInt(n) m; };				\
  __attribute__((noipa)) struct S##n					\
  make##n (unsigned long long x)					\
  {									\
    union { unsigned long long r; struct S##n s; } u = { x };		\
    return u.s;								\
  }									\
  __attribute__((noipa)) struct U##n					\
  umake##n (unsigned long long x)					\
  {									\
    union { unsigned long long r; struct U##n s; } u = { x };		\
    return u.s;								\
  }									\
  __attribute__((noipa)) struct S##n					\
  add##n (long long x)							\
  {									\
    struct S##n s;							\
    s.m = (_BitInt(n)) (x + 5);						\
    return s;								\
  }									\
  __attribute__((noipa)) long long					\
  copy##n (unsigned long long x)					\
  {									\
    union { unsigned long long r; struct S##n s; } u = { x };		\
    struct S##n s = u.s;						\
    return s.m;								\
  }									\
  void									\
  test##n (unsigned long long x)					\
  {									\
    struct S##n s = make##n (x);					\
    if (s.m != SEXT (x, n))						\
      __builtin_abort ();						\
    struct U##n u = umake##n (x);					\
    if (u.m != ZEXT (x, n))						\
      __builtin_abort ();						\
    s = add##n (x);							\
    if (s.m != SEXT (x + 5, n))						\
      __builtin_abort ();						\
    if (copy##n (x) != SEXT (x, n))					\
      __builtin_abort ();						\
  }

T (31)
T (33)
T (47)
T (48)
T (63)

struct P { _BitInt(31) a, b; };

__attribute__((noipa)) struct P
pair (unsigned long long x)
{
  union { unsigned long long r; struct P s; } u = { x };
  return u.s;
}

#if __BITINT_MAXWIDTH__ >= 127 && defined (__SIZEOF_INT128__)
struct W { _BitInt(95) m; };

__attribute__((noipa)) struct W
wide (unsigned __int128 x)
{
  union { unsigned __int128 r; struct W s; } u = { x };
  return u.s;
}
#endif

int
main ()
{
  unsigned long long v[] = { 0x1234000000000000ULL - 47, 0xfedcba9876543210ULL,
			     0x5555555555555555ULL, 0xaaaaaaaaaaaaaaaaULL };
  for (int i = 0; i < 4; ++i)
    {
      unsigned long long x = v[i];
      test31 (x);
      test33 (x);
      test47 (x);
      test48 (x);
      test63 (x);
      struct P p = pair (x);
      if (p.a != SEXT (x, 31) || p.b != SEXT (x >> 32, 31))
	__builtin_abort ();
#if __BITINT_MAXWIDTH__ >= 127 && defined (__SIZEOF_INT128__)
      unsigned __int128 y = (unsigned __int128) x << 64 | x;
      struct W w = wide (y);
      if (w.m != (__int128) (y << 33) >> 33)
	__builtin_abort ();
#endif
    }
}
