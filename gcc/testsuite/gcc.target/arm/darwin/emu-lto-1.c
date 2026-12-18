/* Test a program of two files built and linked with -flto in the emulator,
   with a call across the files.  */
/* { dg-do run } */
/* { dg-options "-O2 -flto" } */
/* { dg-additional-sources "emu-lto-2.c" } */

extern int twice (int);

int
main (void)
{
  return twice (21) == 42 ? 0 : 1;
}
