/* An availability attribute for an unknown platform is ignored with a
   warning, which system headers do not get.  */
/* { dg-do compile { target *-*-darwin* } } */

#include "darwin-availability-unknown-os-1.h"

void f (void) __attribute__((availability(bridgeos,unavailable))); /* { dg-warning "platform .bridgeos. is not recognised" } */
void g (void) __attribute__((availability(foo,introduced=99,deprecated=99))); /* { dg-warning "platform .foo. is not recognised" } */

void
h (void)
{
  sys ();
  f ();
  g ();
}

void i (void) __attribute__((availability(foo,bogus))); /* { dg-error "clause .bogus. is not recognised" } */
/* { dg-warning "platform .foo. is not recognised" "" { target *-*-* } .-1 } */
