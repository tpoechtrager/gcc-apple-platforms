/* Test the link command of a driver call that also compiles.  The driver
   hides the -mmacosx-version-min= that it adds for iOS from the compiler.
   The specs of the link still compare it, for example for
   -no_compact_unwind: when the switch is hidden from them as well, the
   link of a call that compiles gets other options than a link of objects.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=14.0 -###" } */

int
main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios 14.0 .* -no_compact_unwind" "link" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
