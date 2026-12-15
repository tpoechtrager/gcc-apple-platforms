/* The stack pointer is 16 byte aligned at every call (AAPCS16, armv7k). */
#include <stdio.h>
#include <stdint.h>
static uintptr_t __attribute__ ((naked, noinline)) getsp (void)
{
  __asm__ ("mov r0, sp\n\tbx lr");
}
static int __attribute__ ((noinline)) deep (int n)
{
  if (n == 0)
    return getsp () & 15;
  return deep (n - 1) | (getsp () & 15);
}
int main (void)
{
  return deep (5) | (getsp () & 15) ? 1 : 0;
}
