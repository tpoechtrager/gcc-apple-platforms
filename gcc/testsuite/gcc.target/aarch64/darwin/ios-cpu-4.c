/* Test that the default CPU for iOS does not apply to macOS.  */
/* { dg-do link } */
/* { dg-additional-options "-mmacosx-version-min=12.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "-mcpu=generic|-mcpu=apple-a12" "no default of iOS" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
