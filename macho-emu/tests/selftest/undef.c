/* Undefined instruction with r0 = 0: must not look like success. */
int main(void)
{
#ifdef __thumb__
  __asm__ volatile ("movs r0, #0\n\t.short 0xde00");
#else
  __asm__ volatile ("mov r0, #0\n\t.long 0xe7f000f0");
#endif
  return 0;
}
