/* A C program does not link libiconv, with the static libgcc as well.  */
/* { dg-do link } */
/* { dg-additional-options "-static-libgcc -###" } */

int main (void)
{
  return 0;
}

/* { dg-bogus "-liconv" "iconv" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
