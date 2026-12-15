/* Function pointers across the compilers: the callee side has functions that it
   hands out and functions that it calls through pointers of the other side.  */
#include <stdarg.h>
struct S { char c; short s; int i; };
struct B { int a[5]; };
typedef int (*cb_int) (int, double, struct S, long long);
typedef struct S (*cb_ret) (struct B, float, long long);
typedef double (*cb_var) (int, ...);
#define N __attribute__ ((noinline))
N int own_int (int a, double d, struct S s, long long l) { return a + (int) d + s.c + s.s + s.i + (int) l; }
N struct S own_ret (struct B b, float f, long long l)
{
  struct S s = { b.a[0] + b.a[4], (short) f, (int) l };
  return s;
}
N double own_var (int n, ...)
{
  va_list ap;
  double s = 0;
  va_start (ap, n);
  while (n--)
    s += va_arg (ap, double);
  va_end (ap);
  return s;
}
cb_int get_int (void) { return own_int; }
cb_ret get_ret (void) { return own_ret; }
cb_var get_var (void) { return own_var; }
N int run_int (cb_int f) { struct S s = { 1, 2, 3 }; return f (10, 2.5, s, 1000); }
N int run_ret (cb_ret f)
{
  struct B b = { { 1, 2, 3, 4, 5 } };
  struct S s = f (b, 3.5f, 77);
  return s.c + s.s * 10 + s.i * 100;
}
N double run_var (cb_var f) { return f (3, 1.5, 2.5, 3.5) + f (0) + f (1, 8.0); }
