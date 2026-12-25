// A __block class object is moved to the heap, and a noexcept block has a
// noexcept type, as in Clang.
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }

#include <Block.h>
extern "C" void abort (void);

static int copies, moves;
struct T
{
  int v;
  T (int x) : v (x) {}
  T (const T &o) : v (o.v) { copies++; }
  T (T &&o) : v (o.v) { moves++; }
};

int
main ()
{
  void (^nb) () noexcept = ^() noexcept { };
  nb ();
  __block T t (1);
  void (^c) () = ^{ t.v++; };
  void (^h) () = Block_copy (c);
  h ();
  c ();
  if (t.v != 3 || copies != 0 || moves != 1)
    abort ();
  Block_release (h);
  return 0;
}
