/* Test the symbols of thread-local variables: the descriptor has the
   visibility and the linkage of the variable, the initial value is local.  */
/* { dg-do compile } */
/* { dg-options "-O0 -mios-version-min=15.0" } */

__thread int hidden __attribute__ ((visibility ("hidden")));
__thread int weak_init __attribute__ ((weak)) = 3;
static __thread int local_init = 4;
static __thread int local_zero;
__thread long aligned __attribute__ ((aligned (64))) = 1;
__thread char big[100] = { 1 };

int *
use (void)
{
  local_zero = 1;
  return &local_init;
}

/* { dg-final { scan-assembler {\.private_extern _hidden\n\t\.globl _hidden\n\t\.tbss\t_hidden\$tlv\$init, 4, 2\n} } } */
/* { dg-final { scan-assembler {\.globl _weak_init\n\t\.weak_definition _weak_init\n} } } */
/* { dg-final { scan-assembler {_weak_init\$tlv\$init:\n\t\.long\t3\n} } } */
/* { dg-final { scan-assembler-not {\.globl _local_init} } } */
/* { dg-final { scan-assembler {_local_init\$tlv\$init:\n\t\.long\t4\n} } } */
/* { dg-final { scan-assembler {\.tbss\t_local_zero\$tlv\$init, 4, 2\n} } } */
/* { dg-final { scan-assembler {\.align\t6\n_aligned\$tlv\$init:\n} } } */
/* { dg-final { scan-assembler {_big\$tlv\$init:\n\t\.ascii "\\1\\0"\n\t\.space 98\n} } } */
