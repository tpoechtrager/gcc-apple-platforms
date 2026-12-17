/* Test that an SDK older than the default deployment target lowers the
   default to the version of the SDK, as the default of Clang is the version
   of the SDK.  Below iOS 5.0, the program links libgcc_s.1 of the system.  */
/* { dg-do link { target { ! armv7k*-*-* } } } */
/* { dg-additional-options "-isysroot /nonexistent/iPhoneOS4.2.sdk -###" } */

int
main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios 4.2 4.2 .* -lgcc_s\\.1 " "default" { target { ! armv7k*-*-* } } 0 } */
/* { dg-excess-errors "" } */
