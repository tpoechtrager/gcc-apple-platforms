/* Test the start file and the system libraries for iOS 4.2, where the unwinder
   is in libgcc_s.1.dylib.  */
/* { dg-do link } */
/* { dg-options "-mios-version-min=4.2 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-lcrt1.3.1.o .* -lSystem -lgcc_s.1 " "4.2" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
