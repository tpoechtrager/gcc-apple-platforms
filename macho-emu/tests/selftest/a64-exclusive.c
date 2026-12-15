/* A load-exclusive from an address that is not 4 byte aligned: the hardware faults. */
int main(void)
{
  static int data[4] __attribute__((aligned(16)));
  char *p = (char *) data + 1;
  unsigned int v;
  __asm__ volatile ("ldxr %w0, [%1]" : "=r" (v) : "r" (p) : "memory");
  return (int) (v & 0);
}
