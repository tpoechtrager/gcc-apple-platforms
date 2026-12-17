// Class parameters passed by invisible reference: the invoke function must
// hand the caller's object on, not copy it, and the caller destroys it.
// { dg-do run }
// { dg-require-effective-target blocks_runtime }

#include <Block.h>
extern "C" void abort (void);

static int ctors, copies, dtors;
struct S
{
  int v;
  S (int x) : v (x) { ctors++; }
  S (const S &o) : v (o.v + 100) { copies++; }
  ~S () { dtors++; }
};

int
main ()
{
  int (^b) (S, int) = ^(S s, int k) { return s.v + k; };
  {
    S a (1);
    if (b (a, 5) != 106)
      abort ();
    if (copies != 1 || dtors != 1)
      abort ();
  }
  if (ctors != 1 || copies != 1 || dtors != 2)
    abort ();
  int base = 1000;
  int (^c) (S, S) = ^(S x, S y) { return base + x.v + y.v; };
  int (^d) (S, S) = Block_copy (c);
  S p (1), q (2);
  if (d (p, q) != 1000 + 101 + 102)
    abort ();
  Block_release (d);
  return 0;
}
