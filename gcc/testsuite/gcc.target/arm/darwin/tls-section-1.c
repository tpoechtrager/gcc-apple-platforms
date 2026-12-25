/* Test the section attribute of thread-local variables with the thread-local
   variables of Darwin.  Clang does not diagnose it: the initial value of a
   variable goes into the named section and the descriptor stays in
   __thread_vars, also when the variable has no initializer or is static.  */
/* { dg-do compile { target { ! armv7k-*-darwin* } } } */
/* { dg-options "-O2 -march=armv7-a -mthumb -mios-version-min=9.0" } */

__thread int a __attribute__ ((section ("__DATA,__foo"))) = 3;
__thread int b __attribute__ ((section ("__DATA,__bar")));
static __thread int c __attribute__ ((section ("__DATA,__baz"))) = 5;

int
f (void)
{
  return a + b + c;
}

/* { dg-final { scan-assembler {\.section __DATA,__foo\n(\t\.align[ \t][0-9]\n)?_a\$tlv\$init:} } } */
/* { dg-final { scan-assembler {\.section __DATA,__bar\n(\t\.align[ \t][0-9]\n)?_b\$tlv\$init:} } } */
/* { dg-final { scan-assembler {\.section __DATA,__baz\n(\t\.align[ \t][0-9]\n)?_c\$tlv\$init:} } } */
/* { dg-final { scan-assembler {\.section __DATA,__thread_vars,thread_local_variables\n(\t\.align[ \t][0-9]\n)?_a:} } } */
