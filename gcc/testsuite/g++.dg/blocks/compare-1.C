// The composite type that is made after an error in a comparison or a
// conditional expression with a block pointer is no block pointer.
// { dg-do compile { target c++11 } }

typedef void (^B) (void);
typedef void (^B2) (int);

void
f (B b, B2 b2, B *p, B2 *p2, void **v, bool c)
{
  bool r = p == v; // { dg-error "distinct pointer types" }
  r = v != p; // { dg-error "distinct pointer types" }
  r = p == p2; // { dg-error "distinct pointer types" }
  (void) (c ? b : b2); // { dg-error "" }
}
