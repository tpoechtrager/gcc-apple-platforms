/* A float before a zero-length array is passed and returned in an SSE
   register, as Clang does.  */
/* { dg-do run { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2" } */

struct A { float f; int z[0]; };

__attribute__ ((noipa)) float get (struct A s) { return s.f; }
__attribute__ ((noipa)) struct A make (float f) { struct A s; s.f = f; return s; }

int
main (void)
{
  float (*volatile g) (float) = (float (*) (float)) get;
  float (*volatile m) (float) = (float (*) (float)) make;
  if (g (2.5f) != 2.5f || m (3.5f) != 3.5f)
    __builtin_abort ();
  return 0;
}
