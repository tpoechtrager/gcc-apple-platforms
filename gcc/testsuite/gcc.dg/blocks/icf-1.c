/* The internal attributes of blocks have names that IPA ICF can look up.
   Without checking enabled the compiler did not fail before.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fipa-icf" } */

void
f (void)
{
  void (^b) (void) = ^{};
  b ();
}
