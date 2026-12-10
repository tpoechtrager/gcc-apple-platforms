/* Test that a program runs in the emulator, and that a function returns.  */
/* { dg-do run } */

int __attribute__ ((noinline)) f (void)
{
  return 42;
}

int main (void)
{
  return f () - 42;
}
