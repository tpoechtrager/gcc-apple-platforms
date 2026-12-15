/* Aligned multiple word accesses, and plain ldr/str at odd addresses, pass.  */
int main(void)
{
  static int data[8] __attribute__((aligned(8)));
  volatile char *q = (char *) data + 1;
  __asm__ volatile ("ldrd r2, r3, [%0]\n\tstrd r2, r3, [%0, #8]\n\tldm %0, {r2, r3}\n\tstm %0, {r2, r3}\n\t"
		    "vldmia %0, {d0, d1}\n\tvstmia %0, {d0, d1}\n\tldrexd r2, r3, [%0]\n\tclrex"
		    : : "r" (data) : "r2", "r3", "memory");
  *(volatile int *) q = 5;
  return *(volatile int *) q - 5;
}
