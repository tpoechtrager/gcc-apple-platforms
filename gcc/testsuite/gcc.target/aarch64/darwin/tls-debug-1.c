/* Test the debug info of thread-local variables with the thread-local
   variables of Darwin, as Clang emits it: the location of a variable is
   DW_OP_const8u with the address of its descriptor, followed by
   DW_OP_form_tls_address, also with DWARF versions before 5.  */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-O0 -g -gdwarf-3 -dA -mios-version-min=15.0" } */

__thread int a = 3;
__thread int z;
static __thread int s = 5;
extern __thread int e;

int
f (void)
{
  static __thread int fs = 7;
  return a + z + s + e + fs;
}

/* { dg-final { scan-assembler {DW_OP_const8u\n\t\.quad\t_a\n} } } */
/* { dg-final { scan-assembler {DW_OP_const8u\n\t\.quad\t_z\n} } } */
/* { dg-final { scan-assembler {DW_OP_const8u\n\t\.quad\t_s\n} } } */
/* { dg-final { scan-assembler {DW_OP_const8u\n\t\.quad\t_fs\.[0-9]+\n} } } */
/* { dg-final { scan-assembler-times {DW_OP_form_tls_address} 4 } } */
/* { dg-final { scan-assembler-not {DW_OP_GNU_push_tls_address} } } */
