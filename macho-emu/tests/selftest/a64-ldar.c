/* Load-acquire from an address that is not 4 byte aligned: the hardware faults (not every check of
   Unicorn does, --check-align makes the loader check it). */
int main(void)
{
  static int data[4] __attribute__((aligned(16)));
  char *p = (char *) data + 1;
  unsigned int v;
  __asm__ volatile ("ldar %w0, [%1]" : "=r" (v) : "r" (p) : "memory");
  return (int) (v & 0);
}
