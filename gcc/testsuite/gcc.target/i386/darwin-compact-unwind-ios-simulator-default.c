/* Test that the link of the iOS Simulator by default passes
   -no_compact_unwind.  */
/* { dg-do link { target x86_64-*-darwin* } } */
/* { dg-additional-options "-mios-simulator-version-min=15.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-no_compact_unwind" "no_compact_unwind" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
