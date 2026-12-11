/* Test that the link of macOS with -mcompact-unwind -mno-compact-unwind
   passes -no_compact_unwind.  */
/* { dg-do link { target x86_64-*-darwin* } } */
/* { dg-additional-options "-mmacosx-version-min=11.0 -mcompact-unwind -mno-compact-unwind -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-no_compact_unwind" "no_compact_unwind" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
