// Blocks in templates, in lambdas and with a lambda in a block, a block
// that returns a class object, and __block std::string.
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }

#include <Block.h>
#include <string>
#include <functional>
struct Obj { std::string s; Obj (std::string x) : s (x) {} Obj (const Obj &o) : s (o.s) {} };
typedef Obj (^mk) (const char *);
template <typename T> struct Holder
{
  T val;
  int run () { int (^b) (int) = ^(int x) { return (int) val + x; }; return b (1); }
  T get () { T (^g) () = ^{ return val; }; return g (); }
};
extern "C" void abort (void);
int main ()
{
  mk m = ^(const char *c) { return Obj (c); };
  Obj o = m ("abc");
  Holder<int> h = { 41 };
  auto lam = [&] (int a) { int (^in) (int) = ^(int b) { return a + b + h.val; }; return in (1); };
  std::function<int (int)> fn = [] (int a) { int (^q) (int) = ^(int b) { return a * b; }; return q (3); };
  __block std::string acc;
  void (^app) (const char *) = ^(const char *c) { acc += c; };
  app ("x"); app ("y");
  void (^cp) (const char *) = Block_copy (app);
  cp ("z");
  Block_release (cp);
  bool ok = o.s == "abc" && h.run () == 42 && h.get () == 41 && lam (1) == 43 && fn (4) == 12 && acc == "xyz";
  if (!ok) abort ();
  return 0;
}
