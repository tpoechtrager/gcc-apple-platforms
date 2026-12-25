/* Test that the thread-local variables of Darwin work without PIC, as with
   -static, for a processor without movw and movt: the address of the
   descriptor is loaded from the constant pool, relative to the code.  This
   used to be an internal compiler error (unrecognizable insn) for two
   accesses to the same variable.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-O2 -static -marm -march=armv6k -mios-version-min=9.0" } */

struct big { char c[300]; int x; };
__thread struct big bg = { { 1 }, 77 };

int
f (int k)
{
  return bg.c[0] + bg.x + k;
}

/* { dg-final { scan-assembler {\.word\t_bg-\(LPIC[0-9]+\+8\)\n} } } */
/* { dg-final { scan-assembler {ldr\tip, \[r0\]\n\tblx\tip\n} } } */
/* { dg-final { scan-assembler-not {movw} } } */
