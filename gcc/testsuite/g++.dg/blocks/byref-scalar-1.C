// The value of a __block variable that is not of a class or array type is
// initialized as other such variables are.
// { dg-do run }
// { dg-require-effective-target blocks_runtime }
// { dg-additional-options "-std=c++11" }

extern "C" void abort ();

enum E { E0, E1 };
struct S { int m; };
typedef int V __attribute__ ((vector_size (16)));
static int target = 7;

int
main ()
{
  __block int a = 4;
  __block int b {4};
  __block int c = {4};
  __block int d (4);
  __block int e {};
  __block int f;
  __block const int g = 4;
  __block volatile int h = 4;
  __block double i = 4;
  __block E j = E1;
  __block int *k = &target;
  __block int S::*l = &S::m;
  __block V v = { 1, 2, 3, 4 };
  __block V w {1, 2, 3, 4};
  __block _Complex double z = 4;
  __block char s = 'x';
  __block const char *p = "p";
  __block bool q (&target);
  int r = 5;
  __block int copy = r;

  ^{
    S t = { 9 };
    a++, b++, c++, d++, e++, f = 1, h++, i++, copy++;
    j = E0;
    (*k)++;
    if (t.*l != 9)
      abort ();
    v += w;
    z += 1;
    s++;
    p = "r";
    q = !q;
  } ();

  if (a != 5 || b != 5 || c != 5 || d != 5 || e != 1 || f != 1 || g != 4
      || h != 5 || i != 5 || j != E0 || target != 8 || v[3] != 8
      || __real__ z != 5 || s != 'y' || *p != 'r' || q || copy != 6 || r != 5)
    abort ();
  return 0;
}
