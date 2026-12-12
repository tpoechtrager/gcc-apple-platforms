/* { dg-do compile { target ilp32 } } */
/* { dg-options "-mwatchos-version-min=26.0" } */

int dummy;

/* { dg-final { scan-assembler {[.]arch armv8.4-a[+]aes[+]sha3[+]fp16} } } */
