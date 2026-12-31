dnl GCC_CHECK_DARWIN_CLOCK_GETTIME
dnl
dnl This file is free software; you can redistribute it and/or modify
dnl it under the terms of the GNU General Public License as published by
dnl the Free Software Foundation; either version 3, or (at your option)
dnl any later version.
dnl
dnl Set gcc_cv_darwin_clock_gettime to yes if the deployment target has
dnl clock_gettime and <time.h> declares it and the clocks, else to no.
dnl
dnl A link test cannot tell this: it succeeds with a newer SDK and an older
dnl deployment target, where the symbol is imported weakly.  The target triple
dnl does not say either which is the oldest system that the library has to run
dnl on, so ask the compiler.  clock_gettime came with macOS 10.12, iOS 10,
dnl tvOS 10 and watchOS 3, and every visionOS has it.  Mac Catalyst has the
dnl macro of iOS.
AC_DEFUN([GCC_CHECK_DARWIN_CLOCK_GETTIME],
[AC_CACHE_CHECK([for clock_gettime in the deployment target],
  [gcc_cv_darwin_clock_gettime],
  [AC_COMPILE_IFELSE([AC_LANG_PROGRAM(
    [[#if defined __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ < 101200
       #error no clock_gettime
       #endif
      #elif defined __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ < 100000
       #error no clock_gettime
       #endif
      #elif defined __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ < 100000
       #error no clock_gettime
       #endif
      #elif defined __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ < 30000
       #error no clock_gettime
       #endif
      #elif !defined __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__
       #error unknown platform
      #endif
      #include <time.h>
    ]],
    [[
      struct timespec tp;
      clock_gettime (CLOCK_MONOTONIC, &tp);
      clock_gettime (CLOCK_REALTIME, &tp);
    ]])],
    [gcc_cv_darwin_clock_gettime=yes],
    [gcc_cv_darwin_clock_gettime=no])])
])
