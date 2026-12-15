/* ldrd needs a word aligned address, even when unaligned access is allowed. */
int main(void)
{
  static int data[8] __attribute__((aligned(8)));
  volatile char *p = (char *) data + 2;
  __asm__ volatile ("ldrd r2, r3, [%0]" : : "r" (p) : "r2", "r3");
  return 0;
}
