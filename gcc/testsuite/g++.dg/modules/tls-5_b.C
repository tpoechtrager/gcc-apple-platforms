// The importer defines the variable with a dynamic initializer, so it needs
// the TLS wrapper that the header unit declares.
// { dg-module-do run }
// { dg-require-effective-target tls_runtime }
// { dg-add-options tls }
// { dg-additional-options "-fmodules" }

import "tls-5_a.H";

extern "C" void abort ();

int make () { volatile int x = 42; return x; }

thread_local int test::value = make ();

int main ()
{
  int direct = test::value;
  if (direct != 42 || test::get () != 42)
    abort ();
}
