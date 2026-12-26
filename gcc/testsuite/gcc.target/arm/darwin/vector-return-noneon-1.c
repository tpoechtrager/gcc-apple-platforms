/* Without NEON, Clang returns a vector of up to four chars or shorts with one
   element in each register, and a longer one in memory.  */
/* { dg-do run } */
/* { dg-options "-O2 -w" } */

typedef short v4hi __attribute__ ((vector_size (8)));
typedef signed char v8qi __attribute__ ((vector_size (8)));
typedef signed char v16qi __attribute__ ((vector_size (16)));

__attribute__ ((noipa)) v4hi f4hi (void) { return (v4hi) { 1, -2, 3, -4 }; }
__attribute__ ((noipa)) v8qi f8qi (void) { return (v8qi) { 1, -2, 3, -4, 5, -6, 7, -8 }; }
__attribute__ ((noipa)) v16qi
f16qi (void)
{
  return (v16qi) { 1, -2, 3, -4, 5, -6, 7, -8, 9, -10, 11, -12, 13, -14, 15, -16 };
}

int
main (void)
{
#ifndef __ARM_NEON
  signed char m[16];
  int i;

  /* The first two of the four registers.  */
  union { long long l; int i[2]; } l;
  l.l = ((long long (*) (void)) f4hi) ();
  if ((short) l.i[0] != 1 || (short) l.i[1] != -2)
    __builtin_abort ();

  /* The address of the result is in r0.  */
  ((void (*) (signed char *)) f8qi) (m);
  for (i = 0; i < 8; i++)
    if (m[i] != (i & 1 ? -i - 1 : i + 1))
      __builtin_abort ();
  ((void (*) (signed char *)) f16qi) (m);
  for (i = 0; i < 16; i++)
    if (m[i] != (i & 1 ? -i - 1 : i + 1))
      __builtin_abort ();
#endif
  return 0;
}
