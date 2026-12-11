/* Test that the version of an SDK without SDKSettings.json comes from the name
   of its directory, such as iPhoneOS11.4.sdk, for the link command.  The
   directory does not need to exist.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=6.0 -isysroot /nonexistent/iPhoneOS11.4.sdk -###" } */

int
main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios 6.0 11.4 " "sdk" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
