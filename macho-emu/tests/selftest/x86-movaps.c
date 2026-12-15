/* movaps at an address that is not 16 byte aligned: #GP, 121 in the emulator (SIGSEGV, 112, with --native). */
static char buf[64] __attribute__((aligned(16)));
int main(void)
{
  volatile char *p = buf + 4;
  __asm__ volatile("movaps (%0), %%xmm0" : : "r"(p) : "xmm0");
  return 0;
}
