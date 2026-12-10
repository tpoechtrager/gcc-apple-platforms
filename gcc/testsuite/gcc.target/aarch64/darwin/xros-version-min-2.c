/* Test that -mtargetos=visionos is the same as xros, that a major number
   alone is enough, and that the last platform option wins.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-version-min=15.0 -mtargetos=visionos2" } */

#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 20000
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ is defined on visionOS"
#endif

int dummy;
