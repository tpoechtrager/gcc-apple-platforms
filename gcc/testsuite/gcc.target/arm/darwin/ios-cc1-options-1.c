/* Test that the compiler of an iOS target gets the deployment target of the
   platform and not the macOS level that the driver keeps for its specs, and
   that the link command of the same call is the one of iOS.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=8.0 -###" } */

int
main (void)
{
  return 0;
}

/* The command line of the compiler is the one with -D__DYNAMIC__.  A message
   that matches is consumed, so the test for the bogus one comes first.  */
/* { dg-bogus "-D__DYNAMIC__\[^\n\]*mmacosx-version-min" "macos" { target *-*-* } 0 } */
/* { dg-message "-D__DYNAMIC__\[^\n\]* .-mios-version-min=8.0." "cc1" { target *-*-* } 0 } */
/* { dg-message "-platform_version ios 8.0 " "link" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
