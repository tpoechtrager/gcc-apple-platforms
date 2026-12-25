// Calling a block through a variable is a use of the variable, so there is
// no warning that it is set but not used.
// { dg-do compile { target c++11 } }
// { dg-additional-options "-Wall -Wextra" }

void
f ()
{
  void (^b) (int) = ^(int) { };
  b (1);
  int (^c) () = ^{ return 1; };
  int i = c ();
  (void) i;
}
