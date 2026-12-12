/* Test that a link for iOS 8.0 does not get libatomic8_pre7.a.  */
/* { dg-do link } */
/* { dg-options "-arch armv7 -mios-version-min=8.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message " -lgcc -lSystem -no_compact_unwind" "libraries" { target *-*-* } 0 } */
/* { dg-bogus "-latomic8_pre7" "pre7 archive" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
