/* Test the predefined macros of the target.  */
/* { dg-do compile } */
/* { dg-options "-arch armv7 -mios-version-min=6.0" } */

#ifndef __APPLE__
# error "__APPLE__"
#endif
#ifndef __MACH__
# error "__MACH__"
#endif
#ifndef __arm__
# error "__arm__"
#endif
#ifdef __aarch64__
# error "__aarch64__"
#endif
#if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ != 60000
# error "__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__"
#endif
#ifndef __ARM_ARCH_7A__
# error "__ARM_ARCH_7A__"
#endif
#ifndef __LITTLE_ENDIAN__
# error "__LITTLE_ENDIAN__"
#endif
#ifndef __ARM_NEON__
# error "__ARM_NEON__"
#endif

int dummy;
