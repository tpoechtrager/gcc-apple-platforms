#include <stdarg.h>
struct S { char c; short s; int i; };
struct B { int a[5]; };
typedef int (*cb_int) (int, double, struct S, long long);
typedef struct S (*cb_ret) (struct B, float, long long);
typedef double (*cb_var) (int, ...);
extern cb_int get_int (void); extern cb_ret get_ret (void); extern cb_var get_var (void);
extern int run_int (cb_int); extern int run_ret (cb_ret); extern double run_var (cb_var);
int printf (const char *, ...);
static int bad;
int my_int (int a, double d, struct S s, long long l) { return a * 2 + (int) d * 3 + s.c * 5 + s.s * 7 + s.i * 11 + (int) (l / 10); }
struct S my_ret (struct B b, float f, long long l)
{
  struct S s = { b.a[1] + b.a[3], (short) (f * 2), (int) (l + 1) };
  return s;
}
double my_var (int n, ...)
{
  va_list ap;
  double s = 100;
  va_start (ap, n);
  while (n--)
    s += va_arg (ap, double) * 2;
  va_end (ap);
  return s;
}
#define CK(E, V) do { double r_ = (E); if (r_ != (V)) { printf ("%s: %f != %f\n", #E, r_, (double) (V)); bad++; } } while (0)
int main (void)
{
  struct S s = { 1, 2, 3 };
  struct B b = { { 1, 2, 3, 4, 5 } };
  CK (get_int () (10, 2.5, s, 1000), 10 + 2 + 1 + 2 + 3 + 1000);
  CK (get_ret () (b, 3.5f, 77).c, 6); CK (get_ret () (b, 3.5f, 77).s, 3); CK (get_ret () (b, 3.5f, 77).i, 77);
  CK (get_var () (3, 1.5, 2.5, 3.5), 7.5);
  CK (run_int (my_int), 20 + 6 + 5 + 14 + 33 + 100);
  CK (run_ret (my_ret), 6 + 70 * 1 + 78 * 100 - 0 + 0 * 0 + 0 + 0 + 0 * 0 + 0 - 0 + 0 * 1 + 0 * 0 + 0 - 0 - 0);
  CK (run_var (my_var), (100 + 15) + 100 + (100 + 16));
  return bad != 0;
}
