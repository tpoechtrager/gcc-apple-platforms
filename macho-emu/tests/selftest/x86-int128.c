/* __int128 division and multiplication (compiler-rt helpers) and atomics (lock prefix). */
int main(void)
{
  volatile unsigned __int128 a = ((unsigned __int128) 0x123456789abcdefULL << 64) | 0xfedcba9876543210ULL;
  volatile unsigned __int128 b = 0x1000000007ULL;
  unsigned __int128 q = a / b, r = a % b;
  if (q * b + r != a) return 1;
  volatile __int128 s = -12345678901234567LL;
  if (s * 1000000007 / 1000000007 != s) return 2;
  volatile int x = 5;
  if (__atomic_fetch_add(&x, 3, __ATOMIC_SEQ_CST) != 5 || x != 8) return 3;
  int e = 8;
  if (!__atomic_compare_exchange_n(&x, &e, 20, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST) || x != 20) return 4;
  return 0;
}
