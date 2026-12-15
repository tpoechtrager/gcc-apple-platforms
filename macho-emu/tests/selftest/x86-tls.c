/* Thread-local variables of Clang: TLV descriptors, the thunk __tlv_bootstrap (one thread). */
__thread int a = 5;
__thread long long b;
__thread char buf[64] = "hello";
static __thread double dd = 1.5;
int main(void)
{
  a += 3;
  b = (long long) a << 33;
  buf[0] = 'J';
  dd *= a;
  return a == 8 && b == 8LL << 33 && buf[0] == 'J' && buf[1] == 'e' && dd == 12.0 ? 0 : 1;
}
