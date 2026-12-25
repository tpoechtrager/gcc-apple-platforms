/* Test that thread-local variables use the thread-local variables of
   Darwin, as Clang does: a descriptor in __thread_vars for each variable,
   the initial values in __thread_data and __thread_bss, a pointer to the
   descriptor of a variable that another object defines, and an access that
   loads the descriptor address and calls through its first word.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* The tuning of armv7s (Swift) can put an instruction between the movt and
   the add, so it is fixed.  */
/* { dg-options "-O2 -march=armv7-a -mtune=cortex-a8 -mthumb -mios-version-min=9.0" } */

__thread int a = 5;
__thread int z;
extern __thread int ext;

int
f (void)
{
  return a + z + ext;
}

/* { dg-final { scan-assembler {movw\tr0, #:lower16:\(_a-\(LPIC[0-9]+\+4\)\)\n\tmovt\tr0, #:upper16:\(_a-\(LPIC[0-9]+\+4\)\)\nLPIC[0-9]+:\n\tadd\tr0, pc\n} } } */
/* { dg-final { scan-assembler {movw\tr[0-9]+, #:lower16:\(L_ext\$non_lazy_ptr-\(LPIC[0-9]+\+4\)\)\n} } } */
/* { dg-final { scan-assembler {ldr\tip, \[r0\]\n\tblx\tip\n} } } */
/* { dg-final { scan-assembler {\n_a:\n\t\.long\t__tlv_bootstrap\n\t\.long\t0\n\t\.long\t_a\$tlv\$init\n} } } */
/* { dg-final { scan-assembler {\.tbss\t_z\$tlv\$init, 4, 2\n} } } */
/* { dg-final { scan-assembler {_a\$tlv\$init:\n\t\.word\t5\n} } } */
/* { dg-final { scan-assembler {\.section __DATA,__thread_ptr,thread_local_variable_pointers\nL_ext\$non_lazy_ptr:\n\t\.indirect_symbol _ext\n\t\.word\t0\n} } } */
/* { dg-final { scan-assembler-not {emutls} } } */
