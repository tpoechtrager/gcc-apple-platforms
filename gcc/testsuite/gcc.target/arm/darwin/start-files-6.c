/* Test that a dynamic library for iOS 4.2 has no start file.  */
/* { dg-do link } */
/* { dg-options "-mios-version-min=4.2 -dynamiclib -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "dylib1.o|crt1" "dylib" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
