/* Test that the link of macOS does not pass -no_compact_unwind.  With it,
   ld64 drops the compact unwind information of the objects that Clang
   made.  */
/* { dg-do link } */
/* { dg-additional-options "-mmacosx-version-min=11.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "-no_compact_unwind" "no_compact_unwind" { target *-*-* } 0 } */
/* { dg-message "-macos_version_min 11.0" "platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
