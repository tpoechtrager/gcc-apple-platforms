/* Test the start file and the system libraries for iOS 5.1.  */
/* { dg-do link } */
/* { dg-options "-mios-version-min=5.1 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-lcrt1.3.1.o .* -lSystem " "5.1" { target *-*-* } 0 } */
/* { dg-bogus "-lgcc_s" "unwinder" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
