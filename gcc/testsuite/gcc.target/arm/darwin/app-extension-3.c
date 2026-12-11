/* Test that -fapplication-extension does not change the predefined macros.  */
/* { dg-do compile } */
/* { dg-options "-fapplication-extension -mios-version-min=6.0" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 60000
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
