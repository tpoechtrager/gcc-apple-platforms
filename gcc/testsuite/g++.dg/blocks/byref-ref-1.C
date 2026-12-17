// A __block variable of reference type shares the object that it refers to
// with the block, also after the block was copied, and a class whose copy
// constructor takes a non-const reference can be a __block variable
// (Clang accepts both).
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }

#include <Block.h>
extern "C" void abort ();

struct Test
{
  int v;
  Test () : v (1) {}
  Test (Test &o) : v (o.v + 10) {}
};

struct A
{
  int field;
  A () : field (10) {}
  int
  run ()
  {
    __block A &self = *this;
    int (^b) () = ^{ return self.field++; };
    return b () + b ();
  }
};

static void
use (void (^b) ())
{
  b ();
}

template <class T>
static void
tinc (T &x)
{
  __block T &r = x;
  void (^b) () = ^{ r++; };
  b ();
}

int
main ()
{
  int x = 1;
  __block int &r = x;
  void (^inc) () = ^{ r += 2; };
  inc ();
  void (^copy) () = Block_copy (inc);
  copy ();
  inc ();
  if (x != 7)
    abort ();
  Block_release (copy);

  int y = 5;
  __block int &&rr = static_cast<int &&> (y);
  void (^dec) () = ^{ rr--; };
  dec ();
  if (y != 4)
    abort ();

  __block Test t;
  use (^{ t.v++; });
  if (t.v != 2)
    abort ();
  void (^get) () = Block_copy (^{ t.v++; });
  get ();
  Block_release (get);

  int z = 1;
  tinc (z);
  if (z != 2)
    abort ();

  A a;
  if (a.run () != 21 || a.field != 12)
    abort ();
  return 0;
}
