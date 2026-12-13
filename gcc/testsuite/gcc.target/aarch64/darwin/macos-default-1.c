/* Test that the default deployment target of macOS for a target of Darwin 25
   is macOS 26.  Darwin 25 is macOS 26, not macOS 16.  */
/* { dg-do compile { target { *-*-darwin2[5-9]* && lp64 } } } */
/* { dg-require-effective-target darwin_macos } */

#if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ < 260000
# error "the default deployment target is not macOS 26 or later"
#endif

int dummy;
