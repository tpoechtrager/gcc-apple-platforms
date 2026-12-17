// Misuse of blocks in C++.
// { dg-do compile }

int
main ()
{
  int k = 1;
  void (^b) () = ^{ k = 2; };	// { dg-error "read-only" }
  void (*p) () = b;		// { dg-error "cannot convert" }
  static __block int s;		// { dg-error "not allowed on a static local variable" }
  return k;
}
