/* Test the attributes weak_import and availability, which the headers of the
   SDK use.  */
/* { dg-do compile } */
/* { dg-options "-O2 -marm -mios-version-min=6.0" } */

extern int a (void) __attribute__ ((weak_import));
extern int b (void) __attribute__ ((availability (ios, introduced=5.0)));

int f (void)
{
  return a ? a () : b ();
}

/* { dg-final { scan-assembler "\\.weak_reference _a\n" } } */
/* { dg-final { scan-assembler-not "\\.weak_reference _b" } } */
