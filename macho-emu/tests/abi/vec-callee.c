/* Without NEON, Clang passes each element of fewer than 32 bits in a register of its own: not compared. */
typedef signed char v4qi __attribute__ ((vector_size (4)));
typedef short v2hi __attribute__ ((vector_size (4)));
typedef signed char v8qi __attribute__ ((vector_size (8)));
typedef short v4hi __attribute__ ((vector_size (8)));
typedef int v2si __attribute__ ((vector_size (8)));
typedef float v2sf __attribute__ ((vector_size (8)));
typedef signed char v16qi __attribute__ ((vector_size (16)));
typedef int v4si __attribute__ ((vector_size (16)));
typedef float v4sf __attribute__ ((vector_size (16)));
typedef long long v2di __attribute__ ((vector_size (16)));
typedef int v8si __attribute__ ((vector_size (32)));
typedef long long v4di __attribute__ ((vector_size (32)));

#define F(T) \
  T id_##T (T x) { return x; } \
  T sum_##T (int a, T x, int b, T y) { if (a != 7 || b != 3) return x - x; return x + y; } \
  int tail_##T (T x, int a, int b, int c, int d, int e) { return a + b + c + d + e + (int) x[0]; }
/* 4 byte vectors (v4qi, v2hi) are returned differently by Clang: see ABI-DIFFERENCES.md.  */
#ifdef __ARM_NEON__
F (v8qi) F (v4hi) F (v16qi)
#endif
F (v2si) F (v2sf) F (v4si) F (v4sf) F (v2di)
