// The translation unit with the explicit instantiation declaration must not
// define the init function of X<char>::m.  Its wrapper would bind to that
// definition and never run the one of the explicit instantiation.

// { dg-do run { target { c++11 && { ! *-*-darwin* } } } }
// { dg-require-effective-target tls_runtime }
// { dg-add-options tls }
// { dg-additional-sources "thread_local-extern-init2-aux.cc" }

#include "thread_local-extern-init2.h"

extern template thread_local Dtor X<char>::m;
int get (void *);
void *e2 = &X<char>::m;

int
main ()
{
  if (get (e2) != 42)
    __builtin_abort ();
}
