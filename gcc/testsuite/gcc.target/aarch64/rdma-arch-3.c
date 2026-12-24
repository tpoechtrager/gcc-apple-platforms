/* { dg-do compile } */
/* { dg-options "-march=armv8.1-a+nordma" } */

void f (void) {}

/* { dg-final { scan-assembler {\.arch armv8\.1-a\+crc\+nordma\n} { target { ! *-*-darwin* } } } } */
/* { dg-final { scan-assembler {\.arch armv8\.1-a\+nordm\n} { target *-*-darwin* } } } */
