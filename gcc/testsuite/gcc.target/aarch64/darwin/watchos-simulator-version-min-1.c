/* Test that -mwatchos-simulator-version-min= and its alias select the watchOS
   Simulator.  */
/* { dg-do compile } */
/* { dg-options "-mwatchos-simulator-version-min=9.0 -mwatchsimulator-version-min=10.4" } */

#if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ != 100400
# error "wrong value of __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__"
#endif
#if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ != 100400
# error "wrong value of __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__"
#endif
#ifndef __APPLE_EMBEDDED_SIMULATOR__
# error "__APPLE_EMBEDDED_SIMULATOR__ is not defined"
#endif
#ifdef __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
# error "__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ is defined on watchOS"
#endif

int dummy;
