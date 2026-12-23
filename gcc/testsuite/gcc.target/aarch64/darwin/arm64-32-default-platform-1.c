/* Test that arm64_32 compiles for watchOS when neither an option nor the
   triple selects a platform.  */
/* { dg-do compile { target ilp32 } } */
/* { dg-options "" } */

#ifndef __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__
# error "the default platform is not watchOS"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "the default platform is macOS"
#endif

int dummy;

/* { dg-final { scan-assembler-not "macosx?_version_min|build_version macos" } } */
