/* In Objective-C++ a block pointer converts to id and Class, and to void *,
   as in Clang.  A void * does not convert to a block pointer, and neither
   Class nor void * can be compared with one.  A pointer to NSObject only
   compares with a block.  */
/* { dg-do compile } */

@interface NSObject { Class isa; }
@end

@interface Foo : NSObject
@end

typedef void (^B) (void);
typedef int (^B2) (int);

void
conversions (B b, Class c, Foo *f, NSObject *n, id i, void *v, B2 b2, bool t)
{
  id i1 = b;
  Class c1 = b;
  void *v1 = b;
  Class c2 = (Class) b;
  B b1 = i;
  B b2a = (B) c;
  NSObject *n1 = b;		/* { dg-error "cannot convert" } */
  B b7 = n;			/* { dg-error "cannot convert" } */
  Foo *f1 = b;			/* { dg-error "cannot convert" } */
  B b3 = c;
  B b4 = f;			/* { dg-error "cannot convert" } */
  B b5 = v;			/* { dg-error "invalid conversion" } */
  B b6 = b2;			/* { dg-error "invalid conversion" } */
  (void) (b == i);
  (void) (i == b);
  (void) (b == c);		/* { dg-error "invalid operands to binary expression" } */
  (void) (c == b);		/* { dg-error "invalid operands to binary expression" } */
  (void) (b != c);		/* { dg-error "invalid operands to binary expression" } */
  (void) (b == n);
  (void) (n == b);
  (void) (b != n);
  (void) (b == f);		/* { dg-error "invalid operands to binary expression" } */
  (void) (b == v);		/* { dg-error "invalid operands to binary expression" } */
  (void) (t ? b : c);		/* { dg-error "incompatible operand types" } */
  (void) (t ? i : b);		/* { dg-error "incompatible operand types" } */
  (void) (t ? f : b);		/* { dg-error "incompatible operand types" } */
  (void) i1; (void) c1; (void) v1; (void) c2; (void) b1; (void) b2a;
  (void) n1; (void) b7; (void) f1; (void) b3; (void) b4; (void) b5; (void) b6;
}
