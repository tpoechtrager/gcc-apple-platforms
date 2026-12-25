/* Test that a thread-local variable of a system header does not get the
   warning about emulated thread-local storage, and that the first variable
   of the file itself still gets it.  */
/* { dg-do compile } */
/* { dg-options "-O2 -Wemulated-tls -mios-version-min=7.0" } */

#include "tls-old-target-5.h"

__thread int a = 5; /* { dg-warning "using emulated thread-local storage" } */

int
f (void)
{
  return a + sys_tls;
}
