/* Compiler helpers and emulated TLS of the real libgcc_s (linked as a dylib) instead of the stand-in. */
#include <stdio.h>
__thread int tv = 5;
#ifdef __SIZEOF_INT128__
typedef __int128 wide;
#else
typedef long long wide;   /* the 32-bit targets: __divdi3 and __moddi3 */
#endif
static __attribute__((noinline)) wide div(wide a, int b) { return a / b; }
int main(int c, char **v) {
  wide a = (wide) c * 1000000000000000000LL * (sizeof (wide) > 8 ? 1000 : 9);
  tv++;
  printf("%d %lld\n", tv, (long long) (div(a, 7) % 1000000007));
  return 0;
}
