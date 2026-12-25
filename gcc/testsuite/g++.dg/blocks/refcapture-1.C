// A variable of reference type is captured by reference, so that a
// reference to an object of abstract class type can be used in a block.
// { dg-do run }
// { dg-require-effective-target blocks_runtime }

struct A { virtual void f () = 0; int v; };
struct B : A { void f () {} B () { v = 4; } };

static int
use (int (^b) ())
{
  return b ();
}

static int
g (A &a)
{
  return use (^{ return a.v; });
}

static int
h (A &a)
{
  int (^o) () = ^{ return use (^{ return a.v + 1; }); };
  return o ();
}

int
main ()
{
  B b;
  return g (b) + h (b) - 9;
}
