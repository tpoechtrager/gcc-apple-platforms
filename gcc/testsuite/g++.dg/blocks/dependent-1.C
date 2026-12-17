// __block variables of a dependent type, and of array type.
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }

#include <Block.h>
extern "C" void abort (void);

struct S
{
  int v;
  S (int x) : v (x) {}
  S (const S &o) : v (o.v + 1) {}
};

template <class T> int
f (T init)
{
  __block T x = init;
  void (^inc) (void) = Block_copy (^{ x += 1; });
  inc ();
  inc ();
  Block_release (inc);
  return (int) x;
}

template <class T> int
g (T i)
{
  __block T a[2];
  a[0] = i;
  a[1] = i + 1;
  return a[0] + a[1];
}

template <class T> T
h (T i)
{
  __block T s = i;
  T (^b) (void) = ^{ s = s; return s; };
  return b ();
}

int
main ()
{
  if (f<int> (3) != 5 || f<long> (1) != 3 || g<int> (4) != 9)
    abort ();
  __block S s (1);
  void (^pb) (void) = ^{ s.v += 10; };
  pb ();
  if (s.v != 11)
    abort ();
  if (h (S (3)).v < 3)
    abort ();
  return 0;
}
