/* Test that the name of an SDK directory without a version does not give an
   SDK version.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=6.0 -isysroot /nonexistent/Other.sdk -###" } */

int
main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios 6.0 0.0 " "sdk" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
