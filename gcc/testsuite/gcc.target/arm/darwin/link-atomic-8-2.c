/* Test that the same program links for iOS 8.0, where libSystem has the
   __atomic_*_8 functions (compiler-rt), except __atomic_fetch_nand_8.  libgcc
   has __sync_*_8 and __atomic_fetch_nand_8.  The armv6 SDK has no iOS 8.0.  */
/* { dg-do link { target { ! { armv6*-*-darwin* armv7k*-*-darwin* } } } } */
/* { dg-options "-O1 -std=gnu11 -mios-version-min=8.0" } */

#include "link-atomic-8-1.c"
