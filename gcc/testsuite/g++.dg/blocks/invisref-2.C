// The invoke function of a block hands on a class parameter that is passed
// by invisible reference.  With optimization the call operator is inlined
// into the invoke function, which must still use the object of the caller.
// { dg-do run }
// { dg-require-effective-target blocks_runtime }
// { dg-options "-O2" }

#include <Block.h>
extern "C" void abort (void);

struct S
{
  int v;
  S (int x) : v (x) {}
  S (const S &o) : v (o.v + 100) {}
  ~S () {}
};

typedef int (^blk_t) (S, int);

__attribute__ ((noinline)) static int
call (blk_t b, int v)
{
  S a (v);
  return b (a, 5);
}

__attribute__ ((noinline)) static blk_t
make (int base)
{
  return Block_copy (^(S s, int k) { return base + s.v + k; });
}

int
main ()
{
  blk_t b = make (1000);
  if (call (b, 1) != 1000 + 101 + 5)
    abort ();
  Block_release (b);
  return 0;
}
