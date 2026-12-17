/* Test that a newer SDK keeps the default deployment target.  */
/* { dg-do link { target { ! armv7k*-*-* } } } */
/* { dg-additional-options "-isysroot /nonexistent/iPhoneOS11.4.sdk -###" } */

int
main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios (6.0|4.2) 11.4 " "default" { target { ! armv7k*-*-* } } 0 } */
/* { dg-excess-errors "" } */
