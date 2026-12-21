// The comm page of x86_64 macOS (0x7fffffe00000): the signature and the CPU capabilities, which Apple's tools read
// directly. The translation bit (62, Rosetta) must be clear. Exit code 0 when all checks pass, else the number of the
// first failed check.
#include <stdint.h>
#include <string.h>

#define COMM_PAGE 0x7fffffe00000ull

int main(void) {
  const volatile char* page = (const volatile char*)COMM_PAGE;
  char sig[16];

  for (int i = 0; i < 16; i++)
    sig[i] = page[i];

  if (memcmp(sig, "commpage 64-bit", 15))
    return 1;

  uint64_t caps = *(const volatile uint64_t*)(COMM_PAGE + 0x10);

  if (caps & (1ull << 62))
    return 2;

  if (!(caps & 0x4) || !(caps & 0x200)) // SSE2 and 64 bit
    return 3;

  if (((caps >> 16) & 0xff) == 0) // the number of CPUs
    return 4;

  if (*(const volatile uint16_t*)(COMM_PAGE + 0x1e) == 0)
    return 5;
  return 0;
}
