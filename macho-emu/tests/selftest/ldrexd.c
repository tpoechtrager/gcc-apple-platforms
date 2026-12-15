/* ldrexd needs an 8 byte aligned address, a word aligned one is not enough.  */
int main(void)
{
  static int data[8] __attribute__((aligned(8)));
  volatile char *p = (char *) data + 4;
  __asm__ volatile ("ldrexd r2, r3, [%0]" : : "r" (p) : "r2", "r3");
  return 0;
}
