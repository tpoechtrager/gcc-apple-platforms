/* A block does not convert to 'Class' or a protocol-qualified 'id', and
   the other direction needs a cast for everything but 'id'.  Of the
   classes only NSObject converts to and compares with a block.  */
/* { dg-do compile } */

@interface NSObject { Class isa; }
@end
@interface Foo : NSObject
@end
@protocol P
@end

void
f (void (^b) (void), id o, NSObject *n, Foo *foo, Class c, id<P> p)
{
  Class z = b;		/* { dg-error "incompatible block pointer types" } */
  id<P> pp = b;		/* { dg-error "incompatible block pointer types" } */
  void (^b3) (void) = n;	/* { dg-error "incompatible block pointer types" } */
  void (^b4) (void) = c;	/* { dg-error "incompatible block pointer types" } */
  void (^b5) (void) = p;	/* { dg-error "incompatible block pointer types" } */
  void (^b6) (void) = (void (^) (void)) n;
  NSObject *y = b;
  Foo *f1 = b;		/* { dg-error "incompatible block pointer types" } */
  (void) (b == n);
  (void) (n == b);
  (void) (b == foo);	/* { dg-error "invalid operands to binary expression" } */
}
