/* Test that laying out a derived class keeps the protocols of the variants
   of its type that exist before its @interface, such as "Leaf <P1>", and that
   its instance variables follow those of all its superclasses.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu++17" } */
/* The GNU runtime does not construct such instance variables.  */
/* { dg-prune-output "has a user-defined constructor" } */
/* { dg-prune-output "constructors and destructors will not be invoked" } */

typedef struct objc_object { struct objc_class *isa; } *id;

@protocol P1
- (void) m1;
@end
@protocol P2
- (void) m2;
@end

@class Leaf;
extern Leaf <P1> *one;
extern Leaf <P2> *two;
extern Leaf *plain;

__attribute__ ((objc_root_class))
@interface Base { struct objc_class *isa; int a; } @end
@interface Middle : Base { int b; } @end
@interface Leaf : Middle { int c; } @end

struct leaf { void *isa; int a, b, c; };
static_assert (sizeof (Leaf) == sizeof (struct leaf), "Leaf");

/* The same with an instance variable of a C++ class type.  */
struct Obj { Obj (); long l; };
__attribute__ ((objc_root_class))
@interface Holder { struct objc_class *isa; Obj o; } @end
@interface Sub : Holder { int d; } @end
@interface SubSub : Sub { int e; } @end

struct subsub { void *isa; long l; int d, e; };
static_assert (sizeof (SubSub) == sizeof (struct subsub), "SubSub");

void
f (void)
{
  id <P1> a = one;
  id <P2> b = two;
  id <P2> c = one; /* { dg-warning "P2" } */
  id <P1> d = two; /* { dg-warning "P1" } */
  id <P1> e = plain; /* { dg-warning "P1" } */
}
