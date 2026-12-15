int main(void)
{
  static int data[8] __attribute__((aligned(8)));
  volatile char *p = (char *) data + 2;
  __asm__ volatile ("ldm %0, {r2, r3}" : : "r" (p) : "r2", "r3");
  return 0;
}
