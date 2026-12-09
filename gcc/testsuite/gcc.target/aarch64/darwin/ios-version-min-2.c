/* Test the encoding of iOS versions in the version macro: the major number
   is not padded, since a leading zero would make an octal constant.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=9.3.1" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 90301
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif

int dummy;
