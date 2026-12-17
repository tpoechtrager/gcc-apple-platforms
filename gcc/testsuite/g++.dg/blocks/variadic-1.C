// The invoke function of a block with "..." passed the arguments of the "..."
// on to nothing, so va_arg read garbage.
// { dg-do run }
// { dg-require-effective-target blocks_runtime }

#include <stdarg.h>
#include <Block.h>
extern "C" void abort (void);

struct S
{
  int v;
  S (int x) : v (x) {}
  S (const S &o) : v (o.v) {}
  ~S () {}
};

static int
call (int (^b) (int, ...))
{
  return b (3, 1, 2, 3);
}

int
main ()
{
  int k = 100;
  int (^b) (int, ...) = ^int (int n, ...)
    {
      va_list ap;
      va_start (ap, n);
      int s = k;
      for (int i = 0; i < n; i++)
	s += va_arg (ap, int);
      va_end (ap);
      return s;
    };
  if (b (3, 1, 2, 3) != 106 || call (b) != 106)
    abort ();

  /* Nothing is captured.  */
  double (^d) (int, ...) = ^double (int n, ...)
    {
      va_list ap;
      va_start (ap, n);
      double s = 0;
      for (int i = 0; i < n; i++)
	s += va_arg (ap, double);
      va_end (ap);
      return s;
    };
  if (d (2, 1.5, 2.5) != 4.0)
    abort ();

  /* A class with a destructor is captured, and the block is copied.  */
  S s (7);
  int (^c) (int, ...) = Block_copy (^int (int n, ...)
    {
      va_list ap;
      va_start (ap, n);
      int r = s.v;
      for (int i = 0; i < n; i++)
	r += va_arg (ap, int);
      va_end (ap);
      return r;
    });
  int r = c (2, 10, 20);
  Block_release (c);
  if (r != 37)
    abort ();
  return 0;
}
