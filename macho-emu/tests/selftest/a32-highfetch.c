/* arm64_32: the processor takes 32 bit addresses. A branch to an address with garbage in the upper half
   (Clang's code for indirect goto has it, from an 8 byte load of a 4 byte constant) goes to the low half. */
#include <stdint.h>
static int target(void) { return 42; }
int main(void)
{
  uint64_t a = (uint32_t) (uintptr_t) target | 0x7777000000000000ull;
  int r;
  __asm__ volatile ("mov x9, %1\n\tblr x9\n\tmov %w0, w0" : "=r" (r) : "r" (a) : "x0", "x9", "x30", "memory");
  return r == 42 ? 0 : 1;
}
