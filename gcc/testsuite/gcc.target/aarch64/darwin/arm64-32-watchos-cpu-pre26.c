/* { dg-do compile { target ilp32 } } */
/* { dg-options "-mwatchos-version-min=10.2" } */

int dummy;

/* { dg-final { scan-assembler {[.]arch armv8.3-a[+]crypto[+]fp16} } } */
