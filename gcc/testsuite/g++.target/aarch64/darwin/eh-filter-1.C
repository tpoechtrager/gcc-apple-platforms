// Test that the landing pad of an exception specification recognizes the
// negative filter value.  The unwinder of arm64_32 sets only the lower half of
// the register.
// { dg-do run }
// { dg-options "-std=gnu++14 -O2 -Wno-deprecated" }

#include <exception>

struct A { };
struct B { };

static void
handler ()
{
  throw B ();
}

__attribute__ ((noipa)) void
thrower ()
{
  throw A ();
}

__attribute__ ((noipa)) void
filter () throw (B)
{
  thrower ();
}

int
main ()
{
  std::set_unexpected (handler);
  try
    {
      filter ();
    }
  catch (B &)
    {
      return 0;
    }
  return 1;
}
