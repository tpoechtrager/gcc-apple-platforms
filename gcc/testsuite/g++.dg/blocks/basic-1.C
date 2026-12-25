// Blocks in C++: captures of objects and of this, __block variables of
// class type, copies of a block, and a block in a template.
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }

#include <Block.h>
#include <vector>

extern "C" void abort (void);

static int live;

struct Counted
{
  int v;
  Counted (int x) : v (x) { live++; }
  Counted (const Counted &o) : v (o.v) { live++; }
  ~Counted () { live--; }
};

typedef int (^binop) (int, int);

static int
apply (binop f, int a, int b)
{
  return f (a, b);
}

struct T
{
  int base;
  T (int b) : base (b) {}
  int run (int x)
  {
    binop f = ^(int a, int b) { return a + b + base + x; };
    return apply (f, 1, 2);
  }
};

template <typename A> int
tmpl (A v)
{
  int k = 3;
  __block int c = 0;
  auto f = ^(int x) { c += x + k + (int) sizeof (A); };
  f (1);
  f (2);
  return c + (int) v;
}

int
main ()
{
  int k = 10;
  binop add = ^(int a, int b) { return a + b + k; };
  if (apply (add, 1, 2) != 13)
    abort ();
  T t (100);
  if (t.run (1000) != 1103)
    abort ();
  binop c = Block_copy (add);
  k = 99;
  if (c (1, 1) != 12 || add (1, 1) != 12)
    abort ();
  Block_release (c);

  {
    Counted obj (5);
    int (^get) () = ^{ return obj.v; };
    if (live != 2)
      abort ();
    int (^cp) () = Block_copy (get);
    if (live != 3 || cp () != 5)
      abort ();
    Block_release (cp);
    if (live != 2)
      abort ();
  }
  if (live != 0)
    abort ();

  __block std::vector<int> v (3, 7);
  void (^push) (int) = ^(int x) { v.push_back (x); };
  push (1);
  push (2);
  void (^cp) (int) = Block_copy (push);
  cp (3);
  if (v.size () != 6)
    abort ();
  Block_release (cp);
  if (tmpl<int> (5) != 22)
    abort ();
  return 0;
}
