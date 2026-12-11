/* Test that the compiler of an iOS target gets the deployment target of the
   platform and not the macOS level that the driver keeps for its specs, and
   that the link command of the same call is the one of iOS: the startfiles
   of the macOS level of the driver are not used.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=14.0 -###" } */

int
main (void)
{
  return 0;
}

/* The command line of the compiler is the one with -D__DYNAMIC__.  A message
   that matches is consumed, so the tests for the bogus ones come first.  */
/* { dg-bogus "-D__DYNAMIC__\[^\n\]*mmacosx-version-min" "macos" { target *-*-* } 0 } */
/* { dg-bogus "-lcrt1" "startfile" { target *-*-* } 0 } */
/* { dg-message "-D__DYNAMIC__\[^\n\]* .-mios-version-min=14.0." "cc1" { target *-*-* } 0 } */
/* { dg-message "-platform_version ios 14.0 " "link" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
