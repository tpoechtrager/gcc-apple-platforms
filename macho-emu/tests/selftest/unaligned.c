/* A plain ldr from an address that is not word aligned works on ARMv7. */
int main(void)
{
  static int data[8] __attribute__((aligned(8))) = { 0x01020304, 0x05060708 };
  volatile char *p = (char *) data + 1;
  return *(volatile int *) p == 0x08010203 ? 0 : 1;
}
