// A new-expression with a parenthesized block pointer type and a block
// as the initializer is parsed as in Clang; the tentative parse of the
// placement saw "(^)" as the start of a block literal.
// { dg-do compile { target c++11 } }

typedef void (^B) ();

void
f ()
{
  void (^*p) () = new (void (^) ()) (^{});
  B *q = new (B) (^{});
  (void) p; (void) q;
  delete p;
  delete q;
}
