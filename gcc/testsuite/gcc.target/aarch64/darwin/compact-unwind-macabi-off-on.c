/* Test that the link of Mac Catalyst with -mno-compact-unwind
   -mcompact-unwind does not pass -no_compact_unwind.  Without it, ld64
   keeps the compact unwind information of the objects that Clang made.  */
/* { dg-do link } */
/* { dg-additional-options "-mtargetos=ios14.1-macabi -isysroot $srcdir/gcc.target/aarch64/darwin/macos-old-sdk -mno-compact-unwind -mcompact-unwind -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "-no_compact_unwind" "no_compact_unwind" { target *-*-* } 0 } */
/* { dg-message "-platform_version mac-catalyst 14.1" "platform" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
