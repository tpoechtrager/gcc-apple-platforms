/* Test that a link for iOS 6.0 gets libatomic8_pre7.a of libgcc, because the
   libSystem of iOS before 7.0 has no __atomic_*_8 functions.  */
/* { dg-do link } */
/* { dg-options "-arch armv7 -mios-version-min=6.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message " -lgcc -lSystem -latomic8_pre7.?$" "libraries" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
