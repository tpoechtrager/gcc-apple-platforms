// Throw through functions that end with their epilogue.  When ld64 makes
// compact unwind information from the FDEs of GCC, it takes them for
// functions without a frame.
// { dg-do run { target *-*-darwin* } }
// { dg-options "-fno-inline -mcompact-unwind" }

extern "C" void abort ();
int n, destroyed;
struct S { ~S () { ++destroyed; } };

__attribute__ ((noinline)) void
thrower (int i)
{
  S s;
  if (i)
    throw i;
}

__attribute__ ((noinline)) void
middle (int i)
{
  thrower (i);
  n = n + 1;
}

__attribute__ ((noinline)) long
saves_registers (int i, long a, long b, long c, long d)
{
  long r = a * b + c;
  middle (i);
  r += a ^ c;
  middle (i);
  return r + b * d + c + a;
}

int
main ()
{
  S s;
  try
    {
      saves_registers (3, 1, 2, 3, n);
    }
  catch (int e)
    {
      if (e == 3 && destroyed == 1 && n == 0)
	return 0;
    }
  abort ();
}
