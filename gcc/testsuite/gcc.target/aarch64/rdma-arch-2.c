/* "rdm" is accepted as input on all targets.  */
/* { dg-do compile } */
/* { dg-options "-march=armv8-a+rdm" } */

void f (void) {}

/* { dg-final { scan-assembler {\.arch armv8-a\+rdma\n} { target { ! *-*-darwin* } } } } */
/* { dg-final { scan-assembler {\.arch armv8-a\+rdm\n} { target *-*-darwin* } } } */
