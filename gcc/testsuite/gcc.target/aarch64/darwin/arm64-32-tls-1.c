/* Test that arm64_32 uses the thread-local variables of Darwin as Clang
   does: the descriptor has three 32-bit words, and the code loads the
   32-bit address of the descriptor and the 32-bit address of the function.  */
/* { dg-do compile { target { aarch64_32-*-darwin* arm64_32-*-darwin* } } } */
/* { dg-options "-mabi=ilp32 -O2 -mwatchos-version-min=9.0" } */

__thread int a = 5;
__thread int z;
extern __thread int ext;

int
f (void)
{
  return a + z + ext;
}

/* { dg-final { scan-assembler {adrp\tx0, _a@TLVPPAGE\n\tldr\tw0, \[x0, _a@TLVPPAGEOFF\]\n\tldr\tw16, \[x0\]\n\tblr\tx16\n} } } */
/* { dg-final { scan-assembler {adrp\tx0, _ext@TLVPPAGE\n\tldr\tw0, \[x0, _ext@TLVPPAGEOFF\]\n\tldr\tw16, \[x0\]\n\tblr\tx16\n} } } */
/* { dg-final { scan-assembler {\n_a:\n\t\.long\t__tlv_bootstrap\n\t\.long\t0\n\t\.long\t_a\$tlv\$init\n} } } */
/* { dg-final { scan-assembler {\.tbss\t_z\$tlv\$init, 4, 2\n} } } */
/* { dg-final { scan-assembler {_a\$tlv\$init:\n\t\.long\t5\n} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
