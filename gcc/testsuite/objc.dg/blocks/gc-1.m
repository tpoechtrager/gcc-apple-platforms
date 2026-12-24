/* Finishing the invoke function of a block literal does not collect garbage
   in the middle of an expression.  */
/* { dg-do compile } */
/* { dg-additional-options "--param ggc-min-expand=0 --param ggc-min-heapsize=0" } */

typedef int (^B) (void);
int g (void *, int);

__attribute__((objc_root_class))
@interface Obj
{
  Class isa;
}
- (int) take: (B) b with: (int) n;
- (int) run: (int) x;
@end

@implementation Obj
- (int) take: (B) b with: (int) n { return b () + n; }
- (int) run: (int) x
{
  int n = g (^{ return x; }, 2);
  n += [self take: ^{ return x + 1; } with: [self take: ^{ return n; } with: 3]];
  return n + [self take: (^{ return g (^{ return x; }, x); }) with: x];
}
@end

int
f (Obj *o)
{
  return [o take: ^{ return 1; } with: g (^{ return 2; }, 3)];
}
