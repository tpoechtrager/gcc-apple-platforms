/* Vectors in memory: locals, arrays, spills, structures, arguments on the stack, alloca.
   A wrong alignment hint of vld1/vst1 shows with emu-run --check-align.  */
typedef int v4si __attribute__ ((vector_size (16)));
#ifdef __ARM_NEON__
typedef short v4hi __attribute__ ((vector_size (8)));
#else
typedef int v4hi __attribute__ ((vector_size (8)));
#endif
typedef float v4sf __attribute__ ((vector_size (16)));
struct S { char c; v4si v; v4hi h; };
extern void sinkp (void *);
#define N __attribute__ ((noinline))
N v4si local_array (v4si x, v4si y)
{
  v4si t[5];
  int i;
  for (i = 0; i < 5; i++)
    t[i] = x * (i + 1) + y;
  sinkp (t);
  return t[0] + t[1] + t[2] + t[3] + t[4];
}
N v4si spills (v4si a, v4si b, v4si c, v4si d)
{
  v4si e = a * b, f = c * d, g = a + d, h = b - c, i = a ^ c, j = b | d;
  sinkp (&e);
  return e + f + g + h + i + j + a + b + c + d;
}
N int on_stack (int a, int b, int c, int d, v4si x, v4hi y, v4si z, v4sf f)
{
  return a + b + c + d + x[0] + x[3] + y[1] + z[2] + (int) f[1];
}
N v4si in_struct (struct S s, struct S t)
{
  return s.v + t.v + (v4si) { s.h[0], s.h[1], t.h[0], t.h[1] } + s.c + t.c;
}
/* No alloca of vectors: Clang assumes 16 byte aligned memory there (hints of 16 bytes) but the
   stack is only 4 byte aligned, see ABI-DIFFERENCES.md.  */
#include <stdarg.h>
N int vavec (int n, ...)
{
  va_list ap;
  int s = 0;
  va_start (ap, n);
  while (n--)
    {
      v4si v = va_arg (ap, v4si);
      s += v[0] + v[3];
    }
  va_end (ap);
  return s;
}
void sinkp (void *p) { __asm__ volatile ("" : : "r" (p) : "memory"); }
