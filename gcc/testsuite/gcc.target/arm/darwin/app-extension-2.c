/* Test that -fno-application-extension undoes -fapplication-extension, and
   that without it the linker gets no -application_extension.  */
/* { dg-do link } */
/* { dg-additional-options "-fapplication-extension -fno-application-extension -mios-version-min=6.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "-application_extension" "linker" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
