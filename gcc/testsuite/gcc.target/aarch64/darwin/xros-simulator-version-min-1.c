/* Test that -mtargetos=xros-simulator selects the visionOS Simulator.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=xros2.2-simulator" } */

#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 20200
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on visionOS"
#endif

int dummy;
