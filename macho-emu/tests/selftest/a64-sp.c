/* The stack pointer is 16 byte aligned at every call (arm64 requires it for memory access). */
#include <stdint.h>
static uintptr_t __attribute__ ((naked, noinline)) getsp (void)
{
  __asm__ ("mov x0, sp\n\tret");
}
static int __attribute__ ((noinline)) deep (int n)
{
  volatile char pad[24];
  pad[0] = (char) n;
  if (n == 0)
    return (int) (getsp () & 15);
  return deep (n - 1) | (int) (getsp () & 15);
}
int main(void) { return deep(20); }
