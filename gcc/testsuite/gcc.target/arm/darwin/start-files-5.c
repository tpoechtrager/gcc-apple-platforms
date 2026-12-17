/* Test the start file of a dynamic library for iOS 3.0.  */
/* { dg-do link } */
/* { dg-options "-mios-version-min=3.0 -dynamiclib -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-ldylib1.o .* -lSystem -lgcc_s.1 " "dylib" { target *-*-* } 0 } */
/* { dg-bogus "-lcrt1" "crt1" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
