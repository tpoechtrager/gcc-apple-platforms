/* __mfp8 is passed in a SIMD register and, as in Clang, in a slot of
   8 bytes on the stack.  Darwin extends narrow integer arguments, but not
   this one.  A vector of 8 bytes is passed the same way, so calls between
   the two types work and the other bytes are undefined.  */
/* { dg-do run } */
/* { dg-options "-O2" } */

#include <arm_neon.h>

#define DOUBLES double, double, double, double, double, double, double, double
#define ZEROS 0, 0, 0, 0, 0, 0, 0, 0

static int
u (mfloat8_t a)
{
  unsigned char c;
  __builtin_memcpy (&c, &a, 1);
  return c;
}

__attribute__ ((noipa)) int
get (mfloat8_t a)
{
  return u (a);
}

__attribute__ ((noipa)) int
get_stack (DOUBLES, mfloat8_t a, mfloat8_t b, int x, mfloat8_t c)
{
  return u (a) * 1000000 + u (b) * 1000 + u (c) * 10 + x;
}

__attribute__ ((noipa)) int
get_vector (uint8x8_t a)
{
  return a[0];
}

__attribute__ ((noipa)) int
get_vector_stack (DOUBLES, uint8x8_t a, uint8x8_t b, int x, uint8x8_t c)
{
  return a[0] * 1000000 + b[0] * 1000 + c[0] * 10 + x;
}

/* A constant in an argument of type __mfp8 goes into a general register
   (a bug of the middle end), so load the values from memory.  */
mfloat8_t values[3];

int
main (void)
{
  uint8x8_t a = { 1, 9, 9, 9, 9, 9, 9, 9 };
  uint8x8_t b = { 2, 9, 9, 9, 9, 9, 9, 9 };
  uint8x8_t c = { 3, 9, 9, 9, 9, 9, 9, 9 };
  int (*get_from_vector) (uint8x8_t) = (int (*) (uint8x8_t)) get;
  int (*get_stack_from_vector) (DOUBLES, uint8x8_t, uint8x8_t, int, uint8x8_t)
    = (int (*) (DOUBLES, uint8x8_t, uint8x8_t, int, uint8x8_t)) get_stack;
  int (*vector_from_mfp8) (mfloat8_t)
    = (int (*) (mfloat8_t)) get_vector;
  int (*vector_stack_from_mfp8) (DOUBLES, mfloat8_t, mfloat8_t, int,
				 mfloat8_t)
    = (int (*) (DOUBLES, mfloat8_t, mfloat8_t, int, mfloat8_t))
      get_vector_stack;
  unsigned char bytes[3] = { 1, 2, 3 };

  __builtin_memcpy (values, bytes, 3);
  asm volatile ("" : : "r" (values) : "memory");

  if (get_from_vector (a) != 1
      || get_stack_from_vector (ZEROS, a, b, 7, c) != 1002037
      || vector_from_mfp8 (values[0]) != 1
      || vector_stack_from_mfp8 (ZEROS, values[0], values[1], 7,
				 values[2]) != 1002037)
    __builtin_abort ();
  return 0;
}
