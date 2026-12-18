/* Test that i386 uses the thread-local variables of Darwin, as Clang does:
   the pointer to the descriptor is relative to the PIC base, and the
   descriptor has 32-bit words.  */
/* { dg-do compile { target i?86-*-darwin* } } */
/* { dg-options "-O2 -mmacosx-version-min=10.12 -fpic" } */

__thread int a = 5;
extern __thread int ext;

int
f (void)
{
  return a + ext;
}

/* { dg-final { scan-assembler {movl\t_a@TLVP-L[0-9]+\$pb\(%e[a-z]+\), %eax\n\tcall\t\*\(%eax\)\n} } } */
/* { dg-final { scan-assembler {movl\t_ext@TLVP-L[0-9]+\$pb\(%e[a-z]+\), %eax\n\tcall\t\*\(%eax\)\n} } } */
/* { dg-final { scan-assembler {\n_a:\n\t\.long\t__tlv_bootstrap\n\t\.long\t0\n\t\.long\t_a\$tlv\$init\n} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
