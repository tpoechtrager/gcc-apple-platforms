/* Undefined instruction (udf #0, all zero bits) with x0 = 0: must not look like success. */
int main(void)
{
  __asm__ volatile ("mov x0, #0\n\t.long 0x00000000");
  return 0;
}
