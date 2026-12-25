/* { dg-do compile } */
/* { dg-require-effective-target tls_native } */
/* { dg-options "-O -mtp=tpidrro_el0" } */
/* { dg-skip-if "ELF TLS sequences" { *-*-darwin* } } */

#include "mtp.c"

/* { dg-final { scan-assembler-times {mrs\tx[0-9]+, tpidrro_el0} 1 } } */
