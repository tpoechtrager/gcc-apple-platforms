/* Test that the assembler accepts the NEON constants that are the inverse of
   a VMOV immediate.  */
/* { dg-do assemble } */
/* { dg-options "-O2 -static -marm" } */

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
