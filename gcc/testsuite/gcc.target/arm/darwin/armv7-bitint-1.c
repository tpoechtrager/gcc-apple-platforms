/* Test that armv7, like Clang, rounds a _BitInt of more than 64 bits to
   4 bytes and aligns it to 4.  armv7k rounds to 8 bytes.  */
/* { dg-do compile { target { ! armv7k*-*-* } } } */
/* { dg-additional-options "-std=gnu23 -arch armv7" } */

#define CHECK(n, size)							\
  struct s##n { char c; _BitInt (n) x; char d; };			\
  _Static_assert (sizeof (_BitInt (n)) == size, "");			\
  _Static_assert (_Alignof (_BitInt (n)) == 4, "");			\
  _Static_assert (__builtin_offsetof (struct s##n, x) == 4, "");	\
  _Static_assert (sizeof (struct s##n) == size + 8, "");

CHECK (65, 12)
CHECK (96, 12)
CHECK (97, 16)
CHECK (128, 16)
CHECK (129, 20)
CHECK (156, 20)
CHECK (575, 72)
