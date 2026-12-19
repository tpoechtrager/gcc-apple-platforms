/* Test that the default deployment target of macOS for a target of Darwin 25
   is macOS 26.  Darwin 25 is macOS 26, not macOS 16.  */
/* { dg-do compile { target { *-*-darwin2[5-9]* && lp64 } } } */
/* { dg-require-effective-target darwin_macos } */
/* A triple with a macOS version, such as aarch64-apple-macos12.0, has the
   Darwin version of macOS 26 as well, but sets the default itself.  */
/* { dg-require-effective-target darwin_alias_no_macos_version } */

#if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ < 260000
# error "the default deployment target is not macOS 26 or later"
#endif

int dummy;
