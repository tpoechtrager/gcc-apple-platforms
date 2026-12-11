/* Test that the link of iOS with -mno-compact-unwind passes
   -no_compact_unwind.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=13 -mno-compact-unwind -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-no_compact_unwind" "no_compact_unwind" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
