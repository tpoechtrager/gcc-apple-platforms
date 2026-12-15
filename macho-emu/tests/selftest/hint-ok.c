/* Hints on aligned addresses and vectors without a hint at any address.  */
int main(void)
{
  static int data[16] __attribute__ ((aligned (32)));
  volatile char *p = (char *) data + 16, *q = (char *) data + 4, *r = (char *) data;
  __asm__ volatile ("vld1.64 {d16, d17}, [%0:128]\n\tvst1.64 {d16, d17}, [%0:64]\n\tvld1.32 {d16, d17}, [%1]\n\t"
		    "vst1.32 {d16, d17}, [%1]\n\tvld1.64 {d16-d19}, [%2:256]" : : "r" (p), "r" (q), "r" (r) : "memory", "d16", "d17", "d18", "d19");
  return 0;
}
