/* Test that a NEON constant that is the inverse of a VMOV immediate is
   loaded with VMVN, which every assembler accepts, not with VMOV and
   an immediate that VMOV cannot take.  */
/* { dg-do compile } */
/* { dg-options "-O2 -static -marm -arch armv7" } */

typedef unsigned int v2si __attribute__ ((vector_size (8)));
typedef unsigned int v4si __attribute__ ((vector_size (16)));
typedef unsigned short v4hi __attribute__ ((vector_size (8)));
typedef unsigned short v8hi __attribute__ ((vector_size (16)));
typedef unsigned long long v2di __attribute__ ((vector_size (16)));

v2si f1 (v2si x) { return x + (v2si) { 0xfffffffdu, 0xfffffffdu }; }
v4si f2 (v4si x) { return x + (v4si) { 0xfffffffcu, 0xfffffffcu, 0xfffffffcu, 0xfffffffcu }; }
v4hi f3 (v4hi x) { return x + (v4hi) { 0xfffd, 0xfffd, 0xfffd, 0xfffd }; }
v8hi f4 (v8hi x) { return x + (v8hi) { 0xabff, 0xabff, 0xabff, 0xabff, 0xabff, 0xabff, 0xabff, 0xabff }; }
v2si f5 (v2si x) { return x + (v2si) { 0xffffab00u, 0xffffab00u }; }
v2di f6 (v2di x) { return x + (v2di) { 0xffffffff00000000ULL, 0xffffffff00000000ULL }; }

/* { dg-final { scan-assembler "vmvn\\.i32\td\[0-9\]+, #0x2" } } */
/* { dg-final { scan-assembler "vmvn\\.i32\tq\[0-9\]+, #0x3" } } */
/* { dg-final { scan-assembler "vmvn\\.i16\td\[0-9\]+, #0x2" } } */
/* { dg-final { scan-assembler "vmvn\\.i16\tq\[0-9\]+, #0x5400" } } */
/* { dg-final { scan-assembler "vmvn\\.i32\td\[0-9\]+, #0x54ff" } } */
/* { dg-final { scan-assembler "vmov\\.i64\tq\[0-9\]+, #0xffffffff00000000" } } */
