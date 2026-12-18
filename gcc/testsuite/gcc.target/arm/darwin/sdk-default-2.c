/* Test that an older SDK does not lower an explicit deployment target.  */
/* { dg-do link { target { ! armv7k*-*-* } } } */
/* { dg-additional-options "-mios-version-min=6.0 -isysroot /nonexistent/iPhoneOS4.2.sdk -###" } */

int
main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios 6.0 4.2 " "explicit" { target { ! armv7k*-*-* } } 0 } */
/* { dg-excess-errors "" } */
