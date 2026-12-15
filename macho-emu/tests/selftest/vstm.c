int main(void)
{
  static int data[8] __attribute__((aligned(8)));
  volatile char *p = (char *) data + 2;
  __asm__ volatile ("vstmia %0, {d0, d1}" : : "r" (p) : "memory");
  return 0;
}
