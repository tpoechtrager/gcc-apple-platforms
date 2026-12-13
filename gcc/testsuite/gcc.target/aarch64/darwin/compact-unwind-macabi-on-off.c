/* Test that the link of Mac Catalyst with -mcompact-unwind
   -mno-compact-unwind passes -no_compact_unwind.  */
/* { dg-do link } */
/* { dg-additional-options "-mtargetos=ios14.1-macabi -isysroot $srcdir/gcc.target/aarch64/darwin/macos-old-sdk -mcompact-unwind -mno-compact-unwind -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-no_compact_unwind" "no_compact_unwind" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
