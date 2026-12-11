/* Test that -fapplication-extension is accepted as in Clang, that the linker
   gets -application_extension, and that the compiler defines no macro for
   it.  */
/* { dg-do link } */
/* { dg-additional-options "-fapplication-extension -mios-version-min=6.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message " -application_extension " "linker" { target *-*-* } 0 } */
/* { dg-bogus "unrecognized|unknown" "option" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
