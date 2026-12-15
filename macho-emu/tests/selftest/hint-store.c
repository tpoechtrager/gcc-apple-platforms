int main(void)
{
  static int data[16] __attribute__ ((aligned (32)));
  volatile char *p = (char *) data + 8;
  __asm__ volatile ("vst1.64 {d16, d17}, [%0:64]" : : "r" (p) : "memory");
  __asm__ volatile ("vst1.64 {d16, d17}, [%0:128]" : : "r" (p) : "memory");
  return 0;
}
