/* Run the access of a thread-local variable with values that are live over
   it.  The emulator's function for the call sets r9 and r12 to other values
   before it returns, as the calling convention allows, so a value that the
   compiler keeps in one of them is wrong afterwards.  */
/* { dg-do run } */
/* { dg-require-effective-target arm_thumb2_ok } */
/* { dg-options "-O2" } */
/* { dg-additional-options "-mios-version-min=9.0" { target { ! armv7k-*-darwin* } } } */
/* { dg-additional-options "-mwatchos-version-min=2.0" { target armv7k-*-darwin* } } */

extern void abort (void);

__thread int tv = 100;

#define CHECK(c) do { if (!(c)) abort (); } while (0)

int __attribute__ ((target ("arm"), noinline))
f_arm (int a, int b, int c, int d)
{
  return a + b * 3 + c * 5 + d * 7 + tv;
}

int __attribute__ ((target ("thumb"), noinline))
f_thumb (int a, int b, int c, int d)
{
  return a + b * 3 + c * 5 + d * 7 + tv;
}

/* Many values over two accesses, so that every register is used.  */
int __attribute__ ((noinline))
g (int a, int b, int c, int d, int e, int f, int h, int i)
{
  int x = a * 3 + b * 5 + c * 7 + d * 11 + e * 13 + f * 17 + h * 19 + i * 23;
  tv += x;
  return a + b + c + d + e + f + h + i + tv;
}

int
main (void)
{
  CHECK (f_arm (1, 2, 3, 4) == 1 + 6 + 15 + 28 + 100);
  CHECK (f_thumb (5, 6, 7, 8) == 5 + 18 + 35 + 56 + 100);
  tv = 1000;
  CHECK (g (1, 2, 3, 4, 5, 6, 7, 8)
	 == 36 + 1000 + (3 + 10 + 21 + 44 + 65 + 102 + 133 + 184));
  return 0;
}
