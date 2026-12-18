// The importer defines the variable with a dynamic initializer, so it needs
// the TLS wrapper that the header unit declares.
// { dg-module-do run }
// GCC rejects this for targets with aliases (conflicting declaration of the
// wrapper or init function).
// { dg-skip-if "" { alias } }
// { dg-require-effective-target tls_runtime }
// { dg-add-options tls }
// { dg-additional-options "-fmodules" }

import "tls-7_a.H";

extern "C" void abort ();

int make () { volatile int x = 42; return x; }

thread_local int test::value = make ();

int main ()
{
  int direct = test::value;
  if (direct != 42 || test::get () != 42)
    abort ();
}
