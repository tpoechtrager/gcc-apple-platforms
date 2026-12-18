/* Test that x86_64 uses the thread-local variables of Darwin, as Clang does:
   a descriptor in __thread_vars for each variable, the initial values in
   __thread_data and __thread_bss, and an access that loads the pointer to
   the descriptor, which the linker makes, and calls through its first word.  */
/* { dg-do compile { target x86_64-*-darwin* } } */
/* { dg-options "-O2 -mmacosx-version-min=10.12" } */

__thread int a = 5;
__thread int z;
extern __thread int ext;

int
f (void)
{
  return a + z + ext;
}

/* { dg-final { scan-assembler {movq\t_a@TLVP\(%rip\), %rdi\n\tcall\t\*\(%rdi\)\n} } } */
/* { dg-final { scan-assembler {movq\t_ext@TLVP\(%rip\), %rdi\n} } } */
/* { dg-final { scan-assembler {\n_a:\n\t\.quad\t__tlv_bootstrap\n\t\.quad\t0\n\t\.quad\t_a\$tlv\$init\n} } } */
/* { dg-final { scan-assembler {\.tbss\t_z\$tlv\$init, 4, 2\n} } } */
/* { dg-final { scan-assembler {_a\$tlv\$init:\n\t\.long\t5\n} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
