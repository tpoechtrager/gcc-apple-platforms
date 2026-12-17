/* Test that the compiler gets the deployment target that an older SDK
   lowers.  */
/* { dg-do compile { target { ! armv7k*-*-* } } } */
/* { dg-additional-options "-isysroot /nonexistent/iPhoneOS4.2.sdk" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 40200
#error "the deployment target is not iOS 4.2"
#endif

int dummy;
