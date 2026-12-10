/* Test that a macOS version on the same command line does not become the
   visionOS deployment target.  */
/* { dg-do compile } */
/* { dg-options "-mmacosx-version-min=12.0 -mtargetos=xros1.1" } */

#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 10100
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on visionOS"
#endif

int dummy;
