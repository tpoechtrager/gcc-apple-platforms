/* The conversions of _Float16 are called as Clang and libSystem expect
   them, with the half as an integer.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-options "-O2 -msse2 -mno-f16c -static-libgcc" } */
/* { dg-require-effective-target sse2_runtime } */

static unsigned short seen;

float extend (unsigned int) __asm__ ("___extendhfsf2");
unsigned int trunc_sf (float) __asm__ ("___truncsfhf2");
unsigned int trunc_df (double) __asm__ ("___truncdfhf2");

float
extend (unsigned int a)
{
  seen = a;
  return 1.0f;
}

unsigned int
trunc_sf (float a)
{
  return a == 2.0f ? 0x4200 : 0;
}

unsigned int
trunc_df (double a)
{
  return a == 2.0 ? 0x4400 : 0;
}

union hf { _Float16 f; unsigned short i; };

int
main (void)
{
  volatile unsigned short bits = 0x3c00;
  volatile float f = 2.0f;
  volatile double d = 2.0;
  union hf x;

  x.i = bits;
  if ((float) x.f != 1.0f || seen != 0x3c00)
    __builtin_abort ();
  x.f = (_Float16) f;
  if (x.i != 0x4200)
    __builtin_abort ();
  x.f = (_Float16) d;
  if (x.i != 0x4400)
    __builtin_abort ();
  return 0;
}
