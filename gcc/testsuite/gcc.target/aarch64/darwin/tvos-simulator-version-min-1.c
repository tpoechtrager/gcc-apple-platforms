/* Test that -mtvos-simulator-version-min= and its alias select the tvOS
   Simulator.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-simulator-version-min=14.0 -mappletvsimulator-version-min=15.4" } */

#if __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ != 150400
# error "wrong value of __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__"
#endif
#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 150400
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on tvOS"
#endif

int dummy;
