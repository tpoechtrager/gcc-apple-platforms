/* Test that a macOS version on the same command line does not become the iOS
   deployment target.  */
/* { dg-do compile } */
/* { dg-options "-mmacosx-version-min=12.0 -mios-version-min=14.2" } */

#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 140200
# error "wrong value of __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on iOS"
#endif

int dummy;
