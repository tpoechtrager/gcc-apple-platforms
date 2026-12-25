/* Test the calling convention of armv7k, which is that of the AAPCS with VFP
   registers: a structure of more than 16 bytes that is not a homogeneous
   aggregate is passed by reference, and one of up to 16 bytes is returned in
   r0 to r3.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu11 -arch armv7k -O2" } */

struct s20 { int a[5]; };
struct s16 { int a, b, c, d; };
struct hfa { float f[4]; };

/* The structure is at the address in r0, the second argument is in r1.  */
int
by_ref (struct s20 s, int b)
{
  return s.a[2] + b;
}

/* The caller makes a copy and passes its address.  */
void g (struct s20);
void
call_by_ref (struct s20 *p)
{
  g (*p);
}

struct s16
ret16 (int x)
{
  return (struct s16) { x, x + 1, x + 2, x + 3 };
}

/* The last word of a result in r0 to r3 is in r3.  */
int
use16 (void)
{
  extern struct s16 g16 (void);
  struct s16 s = g16 ();
  return s.d;
}

/* A homogeneous aggregate is returned in s0 to s3.  */
float
use_hfa (void)
{
  extern struct hfa gh (void);
  struct hfa s = gh ();
  return s.f[3];
}

/* Floating point values are passed in VFP registers.  */
double
fp (double a, float b, double c, float d)
{
  return a + b + c + d;
}

/* { dg-final { scan-assembler "ldr\tr0, \\\[r0, #8\\\]" } } */
/* { dg-final { scan-assembler "add\tr0, r0, r1" } } */
/* { dg-final { scan-assembler "adds\tr3, r0, #3" } } */
/* { dg-final { scan-assembler "mov\tr0, r3" } } */
/* { dg-final { scan-assembler "vmov\\.f32\ts0, s3" } } */
/* { dg-final { scan-assembler "vadd\\.f64\td\[0-9\]+, d\[0-9\]+, d0" } } */
