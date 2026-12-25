// Diagnostics of misuse of blocks in C++, as in Clang.
// { dg-do compile { target c++11 } }

typedef void (^B) ();

B
ret_stack ()
{
  int x = 1;
  return ^{ (void) x; };	// { dg-error "returning block that lives on the local stack" }
}

void
operators ()
{
  B b = 0, c = 0;
  bool t = b;
  if (b == c || b != nullptr || !b || (b && c))
    ;
  (void) (b < c);		// { dg-error "invalid operands to binary expression" }
  (void) (b + 1);		// { dg-error "invalid operands to binary expression" }
  (void) *b;			// { dg-error "indirection requires pointer operand" }
  b++;				// { dg-error "cannot increment or decrement" }
  void (*fp) () = b;		// { dg-error "void \\(\\^\\)\\(\\)" }
  (void) t;
}

void
captures ()
{
  int arr[3];
  B b1 = ^{ (void) arr[0]; };	// { dg-error "with an array type inside block" }
}
