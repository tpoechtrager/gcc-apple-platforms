// A __block variable of reference type needs an initializer, and the
// initializer must be valid for the reference.
// { dg-do compile { target c++11 } }

void
f (int x, const int c)
{
  __block int &a;		// { dg-error "declared as reference but not initialized" }
  __block int &b = 3;		// { dg-error "cannot bind non-const lvalue reference" }
  __block const int &d = 3;
  __block int &e = x;
  __block const int &g = c;
  void (^blk) () = ^{ e++; (void) d; (void) b; (void) a; (void) g; };
  blk ();
}
