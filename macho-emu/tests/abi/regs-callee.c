/* A function that uses every callee-saved register of the ABI and many others.  */
extern void destroy (void);
volatile int sink;
__attribute__ ((noinline)) void churn (void)
{
  /* Really change the callee-saved registers, so that the compiler has to save them.  */
  __asm__ volatile ("mov r4, #0\n\tmov r5, #0\n\tmov r6, #0\n\tmov r8, #0\n\tmov r10, #0\n\tmov r11, #0\n\t"
		    "vmov d8, r4, r5\n\tvmov d9, r4, r5\n\tvmov d10, r4, r5\n\tvmov d11, r4, r5\n\t"
		    "vmov d12, r4, r5\n\tvmov d13, r4, r5\n\tvmov d14, r4, r5\n\tvmov d15, r4, r5"
		    : : : "r4", "r5", "r6", "r8", "r10", "r11", "d8", "d9", "d10", "d11", "d12", "d13", "d14", "d15");
  destroy ();
  sink = 1;
}
/* Values live across calls to a function that destroys r0-r3, r9, r12, d0-d7, d16-d31.  */
__attribute__ ((noinline)) int live (int a, int b, int c, int d, double e, double f, double g, double h)
{
  int v1 = a + 1, v2 = b * 3, v3 = c - 5, v4 = d ^ 0x55, v5 = a * b, v6 = c + d, v7 = a - d, v8 = b + c, v9 = a * c, v10 = b * d;
  int v11 = a + b + 11, v12 = c + d + 12, v13 = a ^ b ^ 13, v14 = c ^ d ^ 14, v15 = a - b + 15, v16 = c - d + 16, v17 = a * d + 17, v18 = b * c + 18;
  double w1 = e * 2, w2 = f + 1, w3 = g - e, w4 = h * f, w5 = e + f + g, w6 = h - g;
  int r = 0;
  destroy ();
  r += v1 + v2 + v3 + v4 + v5;
  destroy ();
  r += v6 + v7 + v8 + v9 + v10;
  destroy ();
  r += v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18;
  destroy ();
  return r + (int) (w1 + w2 + w3 + w4 + w5 + w6);
}
