#include <stdarg.h>
#include <string.h>
struct s1 { char a; };
struct s2 { char a, b; };
struct s3 { char a, b, c; };
struct s4 { int a; };
struct s5 { int a; char b; };
struct s8 { int a, b; };
struct s12 { int a, b, c; };
struct s16 { double a, b; };
struct s20 { int a[5]; };
struct sd { double d; };
struct sf { float f; };
struct sll { long long l; };
struct h32 { double d[4]; };
struct w24 { int a[6]; };
typedef int v4si __attribute__ ((vector_size (16)));
extern long long vcall (const char *, ...);
extern long long vfix (int, long long, double, const char *, ...);
int printf (const char *, ...);
static int bad;
static long long mix (long long h, long long v) { return h * 31 + v; }
#define CK(E, V) do { long long r_ = (E), v_ = (V); if (r_ != v_) { printf ("%s: %lld != %lld\n", #E, r_, v_); bad++; } } while (0)
int x1 = 5;
int main (void)
{
  struct s1 a1 = { -3 }; struct s2 a2 = { 4, -5 }; struct s3 a3 = { 6, 7, -8 }; struct s4 a4 = { -9 };
  struct s5 a5 = { 10, -11 }; struct s8 a6 = { 12, -13 }; struct s12 a7 = { 14, 15, -16 };
  struct s16 a8 = { 1.5, -2.5 }; struct s20 a9 = { { 1, -2, 3, -4, 5 } };
  struct h32 ah = { { 1.5, 2.5, -3.5, 4.0 } }; struct w24 aw = { { 1, -2, 3, -4, 5, -6 } }; v4si av = { 3, -4, 5, -6 };
  struct sd ad = { 2.25 }; struct sf af = { 3.5f }; struct sll aq = { 0x123456789abcdefLL };
  long long h;
  h = mix (7, -3); CK (vcall ("c", (char) -3), h); CK (vcall ("c", (signed char) 0xfd), h);
  h = mix (7, -300); CK (vcall ("h", (short) -300), h);
  CK (vcall ("i", -123456), mix (7, -123456));
  CK (vcall ("f", 2.5f), mix (7, 10));
  CK (vcall ("d", 2.75), mix (7, 11));
  CK (vcall ("l", 0x123456789abcdefLL), mix (7, 0x123456789abcdefLL));
  CK (vcall ("L", (long double) 1.25), mix (7, 5));
  CK (vcall ("p", &x1), mix (7, (long long) (unsigned long) &x1));
  CK (vcall ("1", a1), mix (7, -3)); CK (vcall ("2", a2), mix (7, 4 + 256 * -5));
  CK (vcall ("3", a3), mix (7, 6 + 256 * 7 + 65536 * -8)); CK (vcall ("4", a4), mix (7, -9));
  CK (vcall ("5", a5), mix (7, -1)); CK (vcall ("6", a6), mix (7, 12 - 39));
  CK (vcall ("7", a7), mix (7, 14 + 45 - 80)); CK (vcall ("8", a8), mix (7, (long long) (1.5 - 7.5)));
  CK (vcall ("9", a9), mix (7, 1 - 6 + 15 - 28 + 55));
  CK (vcall ("D", ad), mix (7, 9)); CK (vcall ("F", af), mix (7, 14)); CK (vcall ("Q", aq), mix (7, 0x123456789abcdefLL));
  CK (vcall ("H", ah), mix (7, (long long) ((1.5 + 7.5 - 17.5 + 28) * 4)));
  CK (vcall ("W", aw), mix (7, 1 - 6 + 15 - 28 + 55 - 78));
  CK (vcall ("iH", 1, ah), mix (mix (7, 1), (long long) ((1.5 + 7.5 - 17.5 + 28) * 4)));
  CK (vcall ("dWHd", 2.25, aw, ah, 1.5), mix (mix (mix (mix (7, 9), 1 - 6 + 15 - 28 + 55 - 78), (long long) ((1.5 + 7.5 - 17.5 + 28) * 4)), 6));
  /* "V" (va_arg of a vector of 16 bytes) is left out: the va_arg of Clang aligns it to 16 bytes, its own
     calls to 8, and it does not read what Clang passes.  */
  /* mixes: registers run out in the middle of an argument */
  h = 7; h = mix (h, 1); h = mix (h, 0x123456789abcdefLL); h = mix (h, 3); h = mix (h, 0x123456789abcdefLL);
  CK (vcall ("ilil", 1, 0x123456789abcdefLL, 3, 0x123456789abcdefLL), h);
  h = 7; h = mix (h, 1); h = mix (h, 2); h = mix (h, 11); h = mix (h, 4); h = mix (h, 5);
  CK (vcall ("iidii", 1, 2, 2.75, 4, 5), h);
  h = 7; h = mix (h, 9); h = mix (h, 1 - 6 + 15 - 28 + 55); h = mix (h, 12 - 39); h = mix (h, 9); h = mix (h, 0x123456789abcdefLL);
  CK (vcall ("i96dQ", 9, a9, a6, 2.25, aq), h);
  h = 7; h = mix (h, 1); h = mix (h, 2); h = mix (h, 3); h = mix (h, 4); h = mix (h, 5); h = mix (h, 6); h = mix (h, 7); h = mix (h, 8);
  CK (vcall ("iiiiiiii", 1, 2, 3, 4, 5, 6, 7, 8), h);
  h = 7; h = mix (h, 1); h = mix (h, -2); h = mix (h, 3); h = mix (h, -4); h = mix (h, 5);
  CK (vcall ("chichd", (char) 1, (short) -2, 3, (char) -4, (short) 5, 0.0), mix (h, 0));
  CK (vcall ("212343", a2, a1, a2, a3, a4, a3), mix (mix (mix (mix (mix (mix (7, 4 + 256 * -5), -3), 4 + 256 * -5), 6 + 256 * 7 + 65536 * -8), -9), 6 + 256 * 7 + 65536 * -8));
  /* named long long and double before the variable arguments */
  CK (vfix (1, 0x123456789abcdefLL, 2.5, "id", 5, 1.5), mix (mix (mix (1, 1), 0x123456789abcdefLL), 10) * 17 + mix (mix (7, 5), 6));
  CK (vfix (1, 2, 3.0, "l", 0x123456789abcdefLL), mix (mix (mix (1, 1), 2), 12) * 17 + mix (7, 0x123456789abcdefLL));
  return bad != 0;
}
