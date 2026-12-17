/* A block pointer is encoded as @?, by @encode and in the type encoding of
   a method.  */
/* { dg-do run } */

#include <string.h>

extern void abort (void);

typedef void (^Blk) (int);

@interface A
{
  Class isa;
}
- (void) takes: (void (^) (int)) b;
@end
@implementation A
- (void) takes: (void (^) (int)) b { }
@end

int
main (void)
{
  if (strcmp (@encode (void (^) (int)), "@?")
      || strcmp (@encode (Blk), "@?")
      || strcmp (@encode (int (^) (void)), "@?"))
    abort ();
  return 0;
}
