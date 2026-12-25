/* Test the link of armv7k: it has no start file, no libgcc_s.1 (those of
   iOS before 6 and 5), and the compact unwind information stays.  */
/* { dg-do link } */
/* { dg-options "-arch armv7k -###" } */

int main (void)
{
  return 0;
}

/* { dg-message " -lgcc -lSystem.?$" "libraries" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
