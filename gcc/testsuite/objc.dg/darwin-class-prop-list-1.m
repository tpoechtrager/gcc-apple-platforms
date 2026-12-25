/* ld merges a category into its class and reads the property list of the
   class for that.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "NeXT runtime only" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */
/* { dg-additional-sources "darwin-class-prop-list-1a.m" } */

#include "darwin-class-prop-list-1.h"

@implementation R
@synthesize a = _a;
@end

int
main (void)
{
  unsigned int n;

  free (class_copyPropertyList (objc_getClass ("R"), &n));
  if (n != 2)
    abort ();
  return 0;
}
