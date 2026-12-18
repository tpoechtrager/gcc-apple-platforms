// The translation unit that only uses a thread_local variable must not
// define its init function: on ELF, the definition in an executable would
// preempt the one of a shared library.

// { dg-do compile { target { c++11 && { ! *-*-darwin* } } } }
// { dg-require-weak "" }
// { dg-require-effective-target tls }
// { dg-add-options tls }
// { dg-final { scan-assembler "_ZTH1v" } }
// { dg-final { scan-assembler-not "_ZTH1v:" } }

extern thread_local int v;

int
main ()
{
  return v - 42;
}
