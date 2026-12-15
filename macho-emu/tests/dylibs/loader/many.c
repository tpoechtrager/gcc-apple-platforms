/* Calls f1 ... fN, each from a dylib of its own (N is 14 or 15). */
#define F(n) int f##n (void);
F(1) F(2) F(3) F(4) F(5) F(6) F(7) F(8) F(9) F(10) F(11) F(12) F(13) F(14)
#if N > 14
F(15)
#endif
int main (void)
{
  int s = f1 () + f2 () + f3 () + f4 () + f5 () + f6 () + f7 () + f8 () + f9 () + f10 () + f11 () + f12 () + f13 () + f14 ();
#if N > 14
  s += f15 ();
#endif
  return s == N ? 0 : 1;
}
