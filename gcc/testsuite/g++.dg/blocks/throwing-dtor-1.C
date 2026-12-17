// A __block variable and a captured object whose destructor is noexcept (false)
// crashed the compiler when the helper functions were made.
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }

#include <Block.h>
extern "C" void abort (void);

static int live;
struct A
{
  int x;
  A (int v = 0) : x (v) { live++; }
  A (const A &o) : x (o.x) { live++; }
  ~A () noexcept (false) { live--; }
};

static int
test ()
{
  __block A a (3);
  A c (4);
  int (^b) () = Block_copy (^{ a.x++; return a.x + c.x; });
  int r = b ();
  Block_release (b);
  return r;
}

int
main ()
{
  if (test () != 8 || live != 0)
    abort ();
  return 0;
}
