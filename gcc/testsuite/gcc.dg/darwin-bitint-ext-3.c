/* Darwin does not define the padding bits of a _BitInt of more than 32 bits,
   so nothing may read them: not from arguments, return values or memory, and
   not through the _BitInt functions of libgcc.  */
/* { dg-do run { target { bitint && *-*-darwin* } } } */
/* { dg-options "-O2 -std=c23" } */

/* Set the bits of the object at P above bit N - 1 against the sign or zero
   extension of the value.  */
__attribute__ ((noipa)) static void
dirty (void *p, __SIZE_TYPE__ size, int n, int sgn)
{
  unsigned char *c = p;
  int fill = !(sgn && ((c[(n - 1) / 8] >> ((n - 1) % 8)) & 1));
  for (__SIZE_TYPE__ i = n; i < size * 8; i++)
    if (fill)
      c[i / 8] |= 1 << (i % 8);
    else
      c[i / 8] &= ~(1 << (i % 8));
}

#define CHECK(x) do { if (!(x)) __builtin_abort (); } while (0)

/* A and B are the clean values, X and Y those with dirty padding, which the
   functions get as arguments, from memory and as return values.  */
#define OPS(T, N, S, NAME) \
  __attribute__ ((noipa)) static T NAME##_ret (T *p) { return *p; }	\
  __attribute__ ((noipa)) static void					\
  NAME##_ops (T x, T y, T a, T b)					\
  {									\
    CHECK (x == a && y == b);						\
    CHECK ((T) (x + y) == (T) (a + b));					\
    CHECK ((T) (x - y) == (T) (a - b));					\
    CHECK ((T) (x * y) == (T) (a * b));					\
    CHECK (x / y == a / b && x % y == a % b);				\
    CHECK (y / x == b / a && y % x == b % a);				\
    CHECK ((x < y) == (a < b) && (x > y) == (a > b));			\
    CHECK ((x >> 3) == (a >> 3) && (T) (x << 3) == (T) (a << 3));	\
    CHECK ((_BitInt(777)) x == (_BitInt(777)) a);			\
    CHECK ((long long) x == (long long) a);				\
    CHECK (!x == !a && __builtin_popcountg ((unsigned _BitInt(N)) x)	\
	   == __builtin_popcountg ((unsigned _BitInt(N)) a));		\
  }									\
  __attribute__ ((noipa)) static void					\
  NAME (void)								\
  {									\
    static volatile int m = 12345, d = 7;				\
    T a = (T) -m, b = (T) d;						\
    a *= (T) 0x123456789abcdefLL;					\
    T x = a, y = b;							\
    dirty (&x, sizeof x, N, S);						\
    dirty (&y, sizeof y, N, S);						\
    NAME##_ops (x, y, a, b);						\
    NAME##_ops (NAME##_ret (&x), NAME##_ret (&y), a, b);		\
  }

#define BOTH(N) \
  OPS (_BitInt(N), N, 1, s##N) OPS (unsigned _BitInt(N), N, 0, u##N)

BOTH (33) BOTH (47) BOTH (63) BOTH (65) BOTH (96) BOTH (100) BOTH (127)
BOTH (129) BOTH (200) BOTH (257) BOTH (575)

int
main (void)
{
#define RUN(N) s##N (); u##N ();
  RUN (33) RUN (47) RUN (63) RUN (65) RUN (96) RUN (100) RUN (127)
  RUN (129) RUN (200) RUN (257) RUN (575)
  return 0;
}
