// Test that a variable that is threadprivate for OpenMP stays exported with
// the thread-local variables of Darwin.  The code that OpenMP makes for it,
// such as the copyin of a value, uses the variable and not its wrapper, so
// that another file that declares it extern needs the symbol of the variable.
// A thread_local variable that is not threadprivate is not exported.
// { dg-do compile { target { ! armv7k-*-darwin* } } }
// { dg-options "-O0 -fopenmp -mthumb -march=armv7-a -mios-version-min=9.0" }

extern int i;
#pragma omp threadprivate (i)
int i;
thread_local int j;

int
f ()
{
  return i + j;
}

// { dg-final { scan-assembler {\.globl _i\n} } }
// { dg-final { scan-assembler {\.globl __ZTW1j\n} } }
// { dg-final { scan-assembler-not {\.globl _j\n} } }
