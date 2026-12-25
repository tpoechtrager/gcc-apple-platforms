/* A structure with the mode of an Advanced SIMD tuple that is no homogeneous
   aggregate, here because of a zero-length array, is returned in x0 and x1.
   This used to cause an internal compiler error.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { scan-assembler {\tldp\tx0, x1, } } } */

typedef short V4S __attribute__ ((vector_size (8)));
typedef struct { int z[0]; V4S v[2]; } T;
T x;

T f (void) { return x; }
