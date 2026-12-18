/* Test that -fno-emulated-tls is an error for a deployment target without
   thread-local variables, as in Clang.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=7.0 -fno-emulated-tls" } */

__thread int a = 5; /* { dg-error "thread-local storage is not supported for the current target" } */
