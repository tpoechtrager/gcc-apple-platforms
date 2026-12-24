/* { dg-do compile } */
/* { dg-require-effective-target ilp32 } */
/* { dg-options "-O2" } */

typedef _Float16 half;
typedef struct __attribute__((packed)) { half a, b; } packed_pair;
typedef struct { half a __attribute__((aligned(4))); half b; } aligned_pair;

#define INTS int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7
#define HALVES half h0, half h1, half h2, half h3, half h4, half h5, half h6, half h7
#define ZEROS 0, 0, 0, 0, 0, 0, 0, 0

#define TEST_PAIR(NAME, TYPE)						\
  int read_##NAME (INTS, HALVES, char c, TYPE p, int n, ...);		\
  int pass_##NAME (TYPE p, int value)					\
  {									\
    return read_##NAME (ZEROS, ZEROS, 3, p, 4, value);			\
  }									\
  int read_##NAME (INTS, HALVES, char c, TYPE p, int n, ...)		\
  {									\
    __builtin_va_list ap;						\
    __builtin_va_start (ap, n);						\
    int value = __builtin_va_arg (ap, int);				\
    __builtin_va_end (ap);						\
    return c + n + (int) p.a + (int) p.b + value;				\
  }

/* Both pairs spill after a byte.  The ABI aligns them to two bytes.  */
TEST_PAIR (packed, packed_pair)
TEST_PAIR (aligned, aligned_pair)

/* { dg-final { scan-assembler-times {str\s+w[0-9]+, \[sp, 2\]} 2 } } */
/* { dg-final { scan-assembler-times {ldr\s+w[0-9]+, \[sp, 34\]} 2 } } */
