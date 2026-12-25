/* A block in a method can send a message to 'super'.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */

#include <Block.h>
#include <objc/runtime.h>

extern void abort (void);

@interface Base
{
  Class isa;
}
+ (id) make;
- (int) foo;
@end

@interface Obj : Base
{
  int val;
}
- (int) bar;
- (int (^) (int)) maker;
@end

@implementation Base
+ (id) make
{
  return class_createInstance (self, 0);
}
/* A block that captures self retains it.  */
- (id) retain
{
  return self;
}
- (oneway void) release
{
}
- (int) foo
{
  return 1;
}
@end

@implementation Obj
- (int) foo
{
  return 2;
}
- (int) bar
{
  int (^b) (void) = ^{ return [super foo] + [self foo] * 10; };
  return b ();
}
- (int (^) (int)) maker
{
  return Block_copy (^(int x) {
    int (^inner) (void) = ^{ return [super foo] + x; };
    return inner ();
  });
}
@end

int
main (void)
{
  Obj *o = [Obj make];
  if ([o bar] != 21)
    abort ();
  int (^m) (int) = [o maker];
  if (m (5) != 6)
    abort ();
  Block_release (m);
  return 0;
}
