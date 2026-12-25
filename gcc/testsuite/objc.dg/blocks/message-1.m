/* A block is an Objective-C object: it can be the receiver of a message,
   converts to and from 'id', and a block pointer type can be used for the
   parameters and results of methods, for instance variables and for
   properties.  */
/* { dg-do compile } */
/* { dg-additional-options "-Wall -Wno-unused-variable -Wno-unused-but-set-variable" } */

@interface NSObject { Class isa; }
- (id) copy;
- (id) retain;
- (void) release;
- (id) autorelease;
@end

typedef void (^Blk) (int);

@interface A : NSObject
{
  void (^ivb) (int);
  Blk ivt;
}
@property (copy) void (^blk) (int);
@property (nonatomic, copy) Blk blk2;
- (void) setCb: (void (^) (int)) cb;
- (int (^) (char *)) getCb: (id (^) (id, Class, SEL)) x;
- (void) withBlock: (void (^) (void)) b other: (Blk) o;
@end

@implementation A
@synthesize blk = ivb;
@synthesize blk2 = ivt;
- (void) setCb: (void (^) (int)) cb { ivb = cb; }
- (int (^) (char *)) getCb: (id (^) (id, Class, SEL)) x { return 0; }
- (void) withBlock: (void (^) (void)) b other: (Blk) o
{
  [b copy];
  [b release];
}
@end

void
f (A *a, void (^b) (int), id o, NSObject *n)
{
  void (^c) (int);
  id x = b;
  NSObject *y = b;
  void *w = b;
  c = o;
  c = (void (^) (int)) [b copy];
  c = [b copy];
  [b retain];
  [b release];
  id q = [b autorelease];
  a.blk = b;
  c = a.blk;
  [a setCb: b];
  [a withBlock: ^{ } other: b];
  [a withBlock: 0 other: 0];
  [a withBlock: o other: o];
  if (b == o || o == b || b == n || n == b)
    return;
}
