/* Test that the link of the iOS Simulator with -mno-compact-unwind
   -mcompact-unwind does not pass -no_compact_unwind.  Without it, ld64
   keeps the compact unwind information of the objects that Clang made.  */
/* { dg-do link { target x86_64-*-darwin* } } */
/* { dg-additional-options "-mios-simulator-version-min=15.0 -mno-compact-unwind -mcompact-unwind -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "-no_compact_unwind" "no_compact_unwind" { target *-*-* } 0 } */
/* { dg-message "-platform_version ios-simulator 15.0.0" "platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
