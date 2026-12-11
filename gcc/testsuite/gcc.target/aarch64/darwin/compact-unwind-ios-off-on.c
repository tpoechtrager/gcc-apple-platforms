/* Test that the link of iOS with -mno-compact-unwind -mcompact-unwind does
   not pass -no_compact_unwind.  Without it, ld64 keeps the compact unwind
   information of the objects that Clang made.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=13 -mno-compact-unwind -mcompact-unwind -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "-no_compact_unwind" "no_compact_unwind" { target *-*-* } 0 } */
/* { dg-message "-platform_version ios 13.0.0" "platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
