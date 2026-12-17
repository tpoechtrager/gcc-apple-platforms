/* A block converts to and from a plain 'id' and, in Objective-C++, to and
   from 'Class'.  */
/* { dg-do compile } */

@interface NSObject { Class isa; }
@end
@protocol P
@end

void
f (void (^b) (void), id o, NSObject *n, Class c, id<P> p)
{
  NSObject *y = b;	/* { dg-error "cannot convert" } */
  Class z = b;
  id<P> pp = b;		/* { dg-error "cannot convert" } */
  void (^b3) (void) = n;	/* { dg-error "cannot convert" } */
  void (^b4) (void) = c;
  void (^b5) (void) = p;	/* { dg-error "cannot convert" } */
  void (^b6) (void) = (void (^) (void)) n;
}
