/* Test that -fno-emulated-tls is an error for a deployment target without
   thread-local variables, as in Clang, and -femulated-tls asks for emutls
   without a warning on a deployment target that has them.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-mios-version-min=8.0 -fno-emulated-tls" } */

__thread int a = 5; /* { dg-error "thread-local storage is not supported for the current target" } */
