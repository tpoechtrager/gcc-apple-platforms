/* Test that -static generates code without PIC: Darwin makes -fno-pic into
   -fPIC and the ARM back end would use the GOT of ELF.  */
/* { dg-do compile } */
/* { dg-options "-O2 -static -marm -arch armv7 -mtune=cortex-a8" } */

extern int e;
int d;
const char *s = "text";

int f (void)
{
  return d + e + *s;
}

/* { dg-final { scan-assembler-not "GLOBAL_OFFSET_TABLE|GOT|LPIC" } } */
/* { dg-final { scan-assembler "#:lower16:_e" } } */
