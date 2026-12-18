/* Test that thread-local variables use the thread-local variables of
   Darwin, as Clang does: a descriptor in __thread_vars for each variable,
   the initial values in __thread_data and __thread_bss, and an access that
   loads the descriptor and calls through it.  */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2 -mios-version-min=15.0" } */

__thread int a = 5;
__thread int z;
extern __thread int ext;

int
f (void)
{
  return a + z + ext;
}

int *
g (void)
{
  return &a;
}

/* { dg-final { scan-assembler {adrp\tx0, _a@TLVPPAGE\n\tldr\tx0, \[x0, _a@TLVPPAGEOFF\]\n\tldr\tx16, \[x0\]\n\tblr\tx16\n} } } */
/* { dg-final { scan-assembler {adrp\tx0, _ext@TLVPPAGE\n\tldr\tx0, \[x0, _ext@TLVPPAGEOFF\]} } } */
/* { dg-final { scan-assembler {\.section __DATA,__thread_data,thread_local_regular\n\t\.align\t2\n_a\$tlv\$init:\n\t\.long\t5\n} } } */
/* { dg-final { scan-assembler {\.tbss\t_z\$tlv\$init, 4, 2\n} } } */
/* { dg-final { scan-assembler {\.section __DATA,__thread_vars,thread_local_variables\n\t\.align\t3\n_a:\n\t\.quad\t__tlv_bootstrap\n\t\.quad\t0\n\t\.quad\t_a\$tlv\$init\n} } } */
/* { dg-final { scan-assembler {_z:\n\t\.quad\t__tlv_bootstrap\n\t\.quad\t0\n\t\.quad\t_z\$tlv\$init\n} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
