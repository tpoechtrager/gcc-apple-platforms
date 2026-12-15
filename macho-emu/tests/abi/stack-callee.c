typedef int v4si __attribute__ ((vector_size (16)));
extern int sink2 (void *, void *, void *);
volatile int zero;
__attribute__ ((noinline)) static int inner (v4si v, double d, long long l)
{
  return v[0] + (int) d + (int) l;
}
/* Over-aligned locals in a frame whose caller has a 4 byte aligned stack.  */
__attribute__ ((noinline)) int check_align (void)
{
  char c16 __attribute__ ((aligned (16))) = 1;
  double d8 __attribute__ ((aligned (8))) = 2;
  v4si v = { 3, 4, 5, 6 };
  long long l = 7;
  int r = 0;
  if ((unsigned long) &c16 & 15) r |= 1;
  if ((unsigned long) &d8 & 7) r |= 2;
  if ((unsigned long) &v & 15) r |= 4;
  if (zero) r |= inner (v, d8, l);
  if (inner (v, d8, l) != 3 + 2 + 7) r |= 8;
  return r | (c16 != 1) << 4 | (d8 != 2) << 5;
}
__attribute__ ((noinline)) int check_alloca (int n)
{
  char *p = __builtin_alloca (n + 8);
  char c16 __attribute__ ((aligned (16))) = 1;
  p[0] = 1;
  return ((unsigned long) &c16 & 15) | (p[0] != 1);
}
int via_alloca (void) { return check_alloca (zero + 37); }
