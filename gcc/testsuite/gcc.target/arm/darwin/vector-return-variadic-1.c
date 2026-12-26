/* A variadic function returns a small vector in the core registers, as Clang
   does: on armv7k too, where other functions use the VFP registers.  The test
   reads the result through a function type with a result in r0 and r1.  */
/* { dg-do run } */
/* { dg-options "-O2 -w" } */

typedef signed char v2qi __attribute__ ((vector_size (2)));
typedef signed char v4qi __attribute__ ((vector_size (4)));
typedef short v2hi __attribute__ ((vector_size (4)));
typedef float v1sf __attribute__ ((vector_size (4)));

__attribute__ ((noipa)) v2qi f2qi (int k, ...) { return (v2qi) { k, -2 }; }
__attribute__ ((noipa)) v4qi f4qi (int k, ...) { return (v4qi) { k, -2, 3, -4 }; }
__attribute__ ((noipa)) v2hi f2hi (int k, ...) { return (v2hi) { k, -2 }; }
__attribute__ ((noipa)) v1sf f1sf (int k, ...) { return (v1sf) { k }; }

union res { long long l; int i[2]; short h[4]; float f; };

int
main (void)
{
  union res r;

  r.l = ((long long (*) (int, ...)) f2qi) (1);
  if ((signed char) r.i[0] != 1 || (signed char) r.i[1] != -2)
    __builtin_abort ();

  r.l = ((long long (*) (int, ...)) f2hi) (1);
  if ((short) r.i[0] != 1 || (short) r.i[1] != -2)
    __builtin_abort ();

  r.l = ((long long (*) (int, ...)) f4qi) (1);
#ifdef __ARM_NEON
  if ((signed char) r.h[0] != 1 || (signed char) r.h[1] != -2
      || (signed char) r.h[2] != 3 || (signed char) r.h[3] != -4)
#else
  if ((signed char) r.i[0] != 1 || (signed char) r.i[1] != -2)
#endif
    __builtin_abort ();

  r.l = ((long long (*) (int, ...)) f1sf) (1);
  if (r.f != 1)
    __builtin_abort ();

  return 0;
}
