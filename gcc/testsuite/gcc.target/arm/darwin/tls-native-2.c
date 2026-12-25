/* Test the thread-local variables of Darwin in ARM mode on a CPU without
   movw and movt: the offset to the descriptor comes from the literal pool.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-O2 -march=armv6k -marm -mios-version-min=9.0" } */

__thread int a = 5;

int
f (void)
{
  return a;
}

/* { dg-final { scan-assembler {ldr\tip, \[r0\]\n\tblx\tip\n} } } */
/* { dg-final { scan-assembler {add\tr0, pc, r0\n} } } */
/* { dg-final { scan-assembler {\.word\t_a-\(LPIC[0-9]+\+8\)\n} } } */
/* { dg-final { scan-assembler-not {movw} } } */
/* { dg-final { scan-assembler {\n_a:\n\t\.long\t__tlv_bootstrap\n} } } */
