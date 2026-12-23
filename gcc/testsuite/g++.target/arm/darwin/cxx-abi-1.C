// Test the guard variables of the ARM C++ ABI: 32 bits, the lowest bit says
// that the initialization is done.
// { dg-do compile }
// { dg-options "-O2 -marm" }

extern int init ();

int &f ()
{
  static int i = init ();
  return i;
}

// { dg-final { scan-assembler "__ZGVZ1fvE1i,4,2" } }
// { dg-final { scan-assembler "tst\tr\[0-9\]+, #1" } }
