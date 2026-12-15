/* A vld1 with a 128 bit alignment hint at an address that is only word aligned.  */
int main(void)
{
  static int data[16] __attribute__ ((aligned (32)));
  volatile char *p = (char *) data + 4;
  __asm__ volatile ("vld1.64 {d16, d17}, [%0:128]" : : "r" (p) : "d16", "d17");
  return 0;
}
