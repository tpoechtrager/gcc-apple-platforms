/* arm64_32: thread-local variables (native, one thread). */
__thread int a = 5;
__thread long long b;
__thread char buf[64] = "hello";
int main(void)
{
  a += 3;
  b = (long long) a << 33;
  buf[0] = 'J';
  return a == 8 && b == 8LL << 33 && buf[0] == 'J' && buf[1] == 'e' ? 0 : 1;
}
