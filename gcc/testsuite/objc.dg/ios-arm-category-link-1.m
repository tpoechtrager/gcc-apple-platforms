/* The ld64 of iOS segfaults when it merges the categories of this object
   unless -no_objc_category_merging is given.  The category has an instance
   method; an empty category links.  */
/* { dg-do link { target arm*-*-darwin* } } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-fobjc-exceptions -lobjc" } */

#include <objc/NSObject.h>

@interface Base : NSObject
- (int) t;
@end

@implementation Base
- (int) t { return 1; }
@end

@interface Base (Extra)
- (int) e;
@end

@implementation Base (Extra)
- (int) e { return 2; }
@end

int
main (void)
{
  return [[Base new] t] + [[Base new] e] == 3 ? 0 : 1;
}
