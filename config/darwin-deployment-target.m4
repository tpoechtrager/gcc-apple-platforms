dnl GCC_CHECK_DARWIN_DEPLOYMENT_TARGET(NAME, MACOS, IOS, TVOS, WATCHOS,
dnl                                    [VISIONOS])
dnl
dnl This file is free software; you can redistribute it and/or modify
dnl it under the terms of the GNU General Public License as published by
dnl the Free Software Foundation; either version 3, or (at your option)
dnl any later version.
dnl
dnl Set gcc_cv_darwin_has_NAME to yes if the deployment target is at least the
dnl given version of its platform, else to no.  A version is the value of the
dnl __ENVIRONMENT_*_VERSION_MIN_REQUIRED__ macro of the platform, and 0 stands
dnl for every version.  Mac Catalyst has the macro of iOS, and visionOS only
dnl __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__.
dnl
dnl A link test cannot tell this: it succeeds with a newer SDK and an older
dnl deployment target, where the symbol is imported weakly.  The target triple
dnl does not say either which is the oldest system that the library has to run
dnl on, so ask the compiler.
AC_DEFUN([GCC_CHECK_DARWIN_DEPLOYMENT_TARGET],
[AC_CACHE_CHECK([for $1 in the deployment target],
  [gcc_cv_darwin_has_$1],
  [AC_COMPILE_IFELSE([AC_LANG_PROGRAM(
    [[#if defined __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ < $2
       #error no $1
       #endif
      #elif defined __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ < $3
       #error no $1
       #endif
      #elif defined __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_TV_OS_VERSION_MIN_REQUIRED__ < $4
       #error no $1
       #endif
      #elif defined __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__ < $5
       #error no $1
       #endif
      #elif defined __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__
       #if __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ < ]]m4_default([$6], [0])[[
       #error no $1
       #endif
      #else
       #error unknown platform
      #endif
    ]], [[]])],
    [gcc_cv_darwin_has_$1=yes],
    [gcc_cv_darwin_has_$1=no])])
])
