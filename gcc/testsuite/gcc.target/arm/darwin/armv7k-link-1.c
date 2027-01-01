/* Test the link of armv7k: it has no start file and no libgcc_s.1 (those of
   iOS before 6 and 5).  */
/* { dg-do link } */
/* { dg-options "-arch armv7k -###" } */

int main (void)
{
  return 0;
}

/* { dg-message " -lgcc -lSystem.?$" "libraries" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
