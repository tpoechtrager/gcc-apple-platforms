// The importer uses the TLS wrappers that the module declares.
// { dg-module-do run }
// GCC rejects this for targets with aliases (conflicting declaration of the
// wrapper or init function).
// { dg-skip-if "" { alias } }
// { dg-require-effective-target tls_runtime }
// { dg-add-options tls }
// { dg-additional-options "-fmodules" }

import M;

extern "C" void abort ();

int main ()
{
  /* The inline functions come first: they bring in the declarations of the
     wrappers.  */
  if (get_value () != 7 || value != 7 || test::get () != 7 || test::member != 7)
    abort ();
}
