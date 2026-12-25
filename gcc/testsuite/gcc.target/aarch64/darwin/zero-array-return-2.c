/* A structure with the mode of an Advanced SIMD tuple that is no homogeneous
   aggregate is returned and passed in general registers.  */
/* { dg-do run } */
/* { dg-options "-O2" } */

typedef short V4S __attribute__ ((vector_size (8)));
typedef struct { int z[0]; V4S v[2]; } T;
struct R { long long a, b; };

__attribute__ ((noipa)) T make (long long a, long long b)
{
  T t;
  __builtin_memcpy (&t.v[0], &a, 8);
  __builtin_memcpy (&t.v[1], &b, 8);
  return t;
}

__attribute__ ((noipa)) long long get (T t, long long x)
{
  long long a, b;
  __builtin_memcpy (&a, &t.v[0], 8);
  __builtin_memcpy (&b, &t.v[1], 8);
  return a + 10 * b + 100 * x;
}

int
main (void)
{
  struct R (*volatile m) (long long, long long)
    = (struct R (*) (long long, long long)) make;
  long long (*volatile g) (long long, long long, long long)
    = (long long (*) (long long, long long, long long)) get;
  struct R r = m (1, 2);
  if (r.a != 1 || r.b != 2 || g (1, 2, 3) != 321)
    __builtin_abort ();
  return 0;
}
