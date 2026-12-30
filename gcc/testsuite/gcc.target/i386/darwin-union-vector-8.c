/* Vectors of __int128 with 32 and 64 bytes, and packed unions of 24, 40 and
   56 bytes, are returned in ymm and zmm registers, as Clang does.  */
/* { dg-do compile { target { *-*-darwin* && lp64 } } } */
/* { dg-options "-O2 -mavx512f -fclang-abi-compat=latest" } */

typedef __attribute__ ((vector_size (16))) float v4f;
typedef __attribute__ ((vector_size (32))) __int128 v2ti;
typedef __attribute__ ((vector_size (64))) __int128 v4ti;
typedef __attribute__ ((vector_size (32))) double v4d;

union i2 { v2ti i; v4d d; };
union __attribute__ ((packed)) p24 { v4f v; double d[3]; };
union __attribute__ ((packed)) p40 { v4f v; double d[5]; };
union __attribute__ ((packed)) p56 { v4f v; double d[7]; };

extern union i2 g1;
extern v2ti g2;
extern v4ti g3;
extern union p24 g4;
extern union p40 g5;
extern union p56 g6;

union i2 f1 (void) { return g1; }
v2ti f2 (void) { return g2; }
v4ti f3 (void) { return g3; }
union p24 f4 (void) { return g4; }
union p40 f5 (void) { return g5; }
union p56 f6 (void) { return g6; }

/* { dg-final { scan-assembler-times {, %ymm0\n} 5 } } */
/* { dg-final { scan-assembler-times {, %zmm0\n} 3 } } */
