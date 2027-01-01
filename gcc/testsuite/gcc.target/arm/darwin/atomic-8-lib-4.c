/* Test that a link for armv6, whose default deployment target is iOS 4.2, gets
   libatomic8_pre7.a after libgcc_s.1.  */
/* { dg-do link } */
/* { dg-options "-arch armv6 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message " -lgcc -lSystem -lgcc_s.1 -latomic8_pre7.?$" "libraries" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
