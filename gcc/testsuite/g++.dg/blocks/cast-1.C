// A block literal after a C-style cast, as in Clang.
// { dg-do compile }

typedef void (^B) (int);
typedef int (^R) (int);
void f (void *);
void g (B);
int h (R, int);

void
t (int y)
{
  void *p = (void *) ^(int x) { (void) x; };
  void *r = reinterpret_cast<void *> (^{ });
  f ((void *) ^{ });
  f ((void *) (^{ }));
  g ((B) ^(int x) { (void) x; });
  g (static_cast<B> (^(int x) { (void) x; }));
  B b = (B) ^(int) { };
  (void) ^{ };
  void *s = (void *) ^int (int x) { return x; };
  int u = h ((R) ^(int x) { return x + y; }, 1);
  (void) p; (void) r; (void) s; (void) b; (void) u;
}

// With a variable in the parentheses, '^' stays the binary operator.
int
x (int a, int b)
{
  return (a) ^ b;
}
