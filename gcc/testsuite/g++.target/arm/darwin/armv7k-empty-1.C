// Test that an empty class is not passed to a function on armv7k: the next
// argument is in r0.
// { dg-do compile }
// { dg-options "-arch armv7k -O2" }

struct E {};

int __attribute__ ((noinline))
f (E, int x)
{
  return x + 1;
}

int
g (int x)
{
  return f (E (), x);
}

// { dg-final { scan-assembler "adds\tr0, r0, #1" } }
// { dg-final { scan-assembler-not "mov\tr1" } }
