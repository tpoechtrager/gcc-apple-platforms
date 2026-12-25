/* Test that -fno-emulated-tls is an error for macOS 10.6, as in Clang.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-mmacosx-version-min=10.6 -fno-emulated-tls" } */

__thread int a = 5; /* { dg-error "thread-local storage is not supported for the current target" } */
