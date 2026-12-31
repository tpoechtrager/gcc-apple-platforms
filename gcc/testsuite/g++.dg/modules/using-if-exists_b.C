// { dg-additional-options "-fmodules" }

import using_if_exists;

Dependent<Empty> empty;
Dependent<Full> full;

void
f ()
{
  full.mf ();
  empty.mf ();			// { dg-error "no member named 'mf'" }
}
