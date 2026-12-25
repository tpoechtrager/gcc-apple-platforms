/* A vector of integers of less than 8 bytes is returned in wider lanes of d0,
   as Clang does.  The run test reads the lanes through a function that
   returns a vector of 8 bytes.  */
/* { dg-do run } */
/* { dg-options "-O2 -w" } */

typedef signed char v2qi __attribute__ ((vector_size (2)));
typedef signed char v4qi __attribute__ ((vector_size (4)));
typedef short v2hi __attribute__ ((vector_size (4)));
typedef short v4hi __attribute__ ((vector_size (8)));
typedef int v2si __attribute__ ((vector_size (8)));

__attribute__ ((noipa)) v2qi f2qi (void) { return (v2qi) { 1, -2 }; }
__attribute__ ((noipa)) v4qi f4qi (void) { return (v4qi) { 1, -2, 3, -4 }; }
__attribute__ ((noipa)) v2hi f2hi (void) { return (v2hi) { 1, -2 }; }

__attribute__ ((noipa)) void
check (v2qi (*a) (void), v4qi (*b) (void), v2hi (*c) (void))
{
  v2qi x = a ();
  v4qi y = b ();
  v2hi z = c ();
  if (x[0] != 1 || x[1] != -2 || y[0] != 1 || y[1] != -2 || y[2] != 3
      || y[3] != -4 || z[0] != 1 || z[1] != -2)
    __builtin_abort ();
}

int
main (void)
{
  v2si a = ((v2si (*) (void)) f2qi) ();
  v4hi b = ((v4hi (*) (void)) f4qi) ();
  v2si c = ((v2si (*) (void)) f2hi) ();

  if ((signed char) a[0] != 1 || (signed char) a[1] != -2
      || (signed char) b[0] != 1 || (signed char) b[1] != -2
      || (signed char) b[2] != 3 || (signed char) b[3] != -4
      || (short) c[0] != 1 || (short) c[1] != -2)
    __builtin_abort ();

  check (f2qi, f4qi, f2hi);
  return 0;
}
