/* Plain loads and stores from addresses that are not aligned work on arm64 (no alignment fault). */
int main(void)
{
  static int data[8] __attribute__((aligned(8))) = { 0x01020304, 0x05060708 };
  volatile char *p = (char *) data + 1;
  *(volatile int *) p = 0x11223344;
  return *(volatile int *) p == 0x11223344 ? 0 : 1;
}
