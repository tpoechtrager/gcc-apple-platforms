/* Test that the link command tells ld64 the architecture, the platform and
   the default version.  */
/* { dg-do link } */
/* { dg-additional-options "-###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-arch armv(6|7s?) -platform_version ios (6.0|4.2) \[0-9\]+(\\.\[0-9\]+)*" "ios" { target *-*-* } 0 } */
/* { dg-bogus "-macos_version_min|-platform_version macos|-macosx_version_min" "macos" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
