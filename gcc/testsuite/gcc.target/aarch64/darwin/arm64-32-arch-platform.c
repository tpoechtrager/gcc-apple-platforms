/* Test that -arch arm64_32 selects watchOS for a Darwin kernel triple.  A
   triple that names the platform keeps it.  */
/* { dg-do compile } */
/* { dg-require-effective-target darwin_kernel_triple } */
/* { dg-options "-arch arm64_32" } */

#ifndef __ENVIRONMENT_WATCH_OS_VERSION_MIN_REQUIRED__
#error the default platform is not watchOS
#endif

int dummy;
