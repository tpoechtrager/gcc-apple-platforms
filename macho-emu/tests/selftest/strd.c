int main(void)
{
  static int data[8] __attribute__((aligned(8)));
  volatile char *p = (char *) data + 4 + 2;
  __asm__ volatile ("strd r2, r3, [%0]" : : "r" (p) : "r2", "r3", "memory");
  return 0;
}
