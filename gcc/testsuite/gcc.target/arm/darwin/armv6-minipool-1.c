/* Test a literal pool that ends in an 8-byte constant, which Apple's ABIs do
   not align.  A load of a symbol close to the end of its range went into the
   entry before it, and was out of range.  */
/* { dg-do assemble } */
/* { dg-options "-arch armv6 -marm -O0 -fPIC" } */

#define N1 asm volatile ("nop");
#define N2 N1 N1
#define N4 N2 N2
#define N8 N4 N4
#define N16 N8 N8
#define N32 N16 N16
#define N64 N32 N32
#define N128 N64 N64
#define N256 N128 N128
#define N512 N256 N256

long long d;
int s;

void
f (void)
{
  d = 0x1111111122222222LL;
  /* 500 instructions.  */
  N256 N128 N64 N32 N16 N4
  asm volatile ("" :: "r" (0x3333333344444444LL));
  /* 768 instructions.  */
  N512 N256
  s = 0x12345678;
}
