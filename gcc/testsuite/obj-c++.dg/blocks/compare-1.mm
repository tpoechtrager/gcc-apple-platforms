// Comparisons and conditional expressions of a block pointer and another
// pointer: the common type is not looked up in the function type of the
// block, and it is no block pointer.
// { dg-do compile }

__attribute__((objc_root_class))
@interface NSObject
{
  Class isa;
}
@end

typedef void (^B) (void);
typedef void (^B2) (int);

bool
eq (B b, id o)
{
  return b == o || o != b;
}

void
cond (B b, B2 b2, id o, bool c)
{
  (void) (c ? b : o); // { dg-error "" }
  (void) (c ? b : b2); // { dg-error "" }
}

bool
ptr (B *b, id *o, NSObject **n, void **v)
{
  bool r = b == o; // { dg-error "distinct pointer types" }
  r |= b == n; // { dg-error "distinct pointer types" }
  r |= b == v; // { dg-error "distinct pointer types" }
  r |= v != b; // { dg-error "distinct pointer types" }
  return r;
}
