// Test that an empty class with a large alignment does not change the place
// of the next arguments on the stack: they are where Clang puts them.
// { dg-do compile }
// { dg-options "-arch armv7k -O2" }

struct __attribute__ ((aligned (16))) E {};

extern void g (int, int, int, int, int, int, int, E, int, int);

void
f (E e)
{
  g (6, 0, 1, 2, 3, 4, 5, e, 7, 8);
}

// The arguments 7 and 8 are at sp + 12 and sp + 16, after r0 to r3 and three
// words.
// { dg-final { scan-assembler "str\t\[a-z0-9\]+, \\\[sp, #12\\\]" } }
// { dg-final { scan-assembler "str\t\[a-z0-9\]+, \\\[sp, #16\\\]" } }
