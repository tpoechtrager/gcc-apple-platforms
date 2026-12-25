/* Conversions between _BitInt of more than 128 bits or so and floating
   point, which call libgcc.  */
/* { dg-do run { target { *-*-darwin* && bitint575 } } } */
/* { dg-options "-std=gnu23" } */
/* { dg-additional-options "-mfp16-format=ieee" { target arm*-*-* } } */

#define CHECK(x) do { if (!(x)) __builtin_abort (); } while (0)

#define TEST(n)								\
  __attribute__ ((noipa)) static void					\
  test##n (void)							\
  {									\
    volatile double d = -0x1.fffffp+60;					\
    volatile float f = 0x1.8p+40f;					\
    volatile _Float16 h = -1234.5f16;					\
    _BitInt (n) a = d;							\
    unsigned _BitInt (n) b = f;						\
    _BitInt (n) c = h;							\
    CHECK (a == -0x1fffff0000000000wb);					\
    CHECK (b == 0x18000000000uwb);					\
    CHECK (c == -1234);							\
    /* Ties round to even.  */						\
    volatile _BitInt (n) v = ((_BitInt (n)) 1 << 60) + (1 << 7);	\
    CHECK ((double) v == 0x1p+60);					\
    v += 1;								\
    CHECK ((double) v == 0x1.0000000000001p+60);			\
    v = -v;								\
    CHECK ((double) v == -0x1.0000000000001p+60);			\
    CHECK ((float) v == -0x1p+60f);					\
    v = 1000;								\
    CHECK ((_Float16) v == 1000.0f16);					\
  }

TEST (65)
TEST (129)
TEST (575)

int
main (void)
{
  test65 ();
  test129 ();
  test575 ();
  return 0;
}
