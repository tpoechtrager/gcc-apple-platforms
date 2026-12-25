/* Test that a link for iOS 7.0 does not get libatomic8_pre7.a: libSystem has
   the __atomic_*_8 functions, and the linker takes them from there.  */
/* { dg-do link } */
/* { dg-options "-arch armv7 -mios-version-min=7.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message " -lgcc -lSystem -no_compact_unwind" "libraries" { target *-*-* } 0 } */
/* { dg-bogus "-latomic8_pre7" "pre7 archive" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
