// Test the calls of functions with an empty class as an argument on
// Darwin: the following arguments are in w1 and w2, and the class is
// not returned in a register.
// { dg-do compile }
// { dg-options "-O2" }

struct B {};
struct A16 {} __attribute__ ((aligned (16)));

int g1 (int o, B x, int p, int q);
int g2 (int o, A16 x, int p, int q);
B g3 (int o);
A16 g4 (int o);

int
c1 ()
{
  B b;
  return g1 (1, b, 2, 3);
}

int
c2 ()
{
  A16 a;
  return g2 (1, a, 2, 3);
}

int
c3 ()
{
  B b = g3 (5);
  A16 a = g4 (6);
  return g1 (1, b, 2, 3) + g2 (1, a, 2, 3);
}

// { dg-final { scan-assembler-times "mov\tw1, 2\n" 4 } }
// { dg-final { scan-assembler-times "mov\tw2, 3\n" 4 } }
// { dg-final { scan-assembler-not "mov\tw3" } }
// { dg-final { scan-assembler-not "mov\tw4" } }
