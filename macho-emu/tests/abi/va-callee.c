/* Variadic callee: the format string tells the types.  c char, h short, i int, f float
   (promoted to double), d double, l long long, L long double, p pointer, 1..9 structs of 1,
   2, 3, 4, 5, 8, 12, 16 and 20 bytes, H 4 doubles (a homogeneous aggregate of 32 bytes), W 6 ints
   (24 bytes), V a vector of 16 bytes, and 'v' passes the va_list on.  */
#include <stdarg.h>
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

static long long mix (long long h, long long v) { return h * 31 + v; }

__attribute__ ((noinline)) long long vsum (const char *fmt, va_list ap)
{
  long long h = 7;
  for (; *fmt; fmt++)
    switch (*fmt)
      {
      case 'c': h = mix (h, (char) va_arg (ap, int)); break;
      case 'h': h = mix (h, (short) va_arg (ap, int)); break;
      case 'i': h = mix (h, va_arg (ap, int)); break;
      case 'f': h = mix (h, (long long) (va_arg (ap, double) * 4)); break;
      case 'd': h = mix (h, (long long) (va_arg (ap, double) * 4)); break;
      case 'l': h = mix (h, va_arg (ap, long long)); break;
      case 'L': h = mix (h, (long long) (va_arg (ap, long double) * 4)); break;
      case 'p': h = mix (h, (long long) (unsigned long) va_arg (ap, void *)); break;
      case '1': { struct s1 s = va_arg (ap, struct s1); h = mix (h, s.a); break; }
      case '2': { struct s2 s = va_arg (ap, struct s2); h = mix (h, s.a + 256 * s.b); break; }
      case '3': { struct s3 s = va_arg (ap, struct s3); h = mix (h, s.a + 256 * s.b + 65536 * s.c); break; }
      case '4': { struct s4 s = va_arg (ap, struct s4); h = mix (h, s.a); break; }
      case '5': { struct s5 s = va_arg (ap, struct s5); h = mix (h, s.a + s.b); break; }
      case '6': { struct s8 s = va_arg (ap, struct s8); h = mix (h, s.a + 3 * s.b); break; }
      case '7': { struct s12 s = va_arg (ap, struct s12); h = mix (h, s.a + 3 * s.b + 5 * s.c); break; }
      case '8': { struct s16 s = va_arg (ap, struct s16); h = mix (h, (long long) (s.a + 3 * s.b)); break; }
      case '9': { struct s20 s = va_arg (ap, struct s20); h = mix (h, s.a[0] + 3 * s.a[1] + 5 * s.a[2] + 7 * s.a[3] + 11 * s.a[4]); break; }
      case 'D': { struct sd s = va_arg (ap, struct sd); h = mix (h, (long long) (s.d * 4)); break; }
      case 'F': { struct sf s = va_arg (ap, struct sf); h = mix (h, (long long) (s.f * 4)); break; }
      case 'Q': { struct sll s = va_arg (ap, struct sll); h = mix (h, s.l); break; }
      case 'H': { struct h32 s = va_arg (ap, struct h32); h = mix (h, (long long) ((s.d[0] + 3 * s.d[1] + 5 * s.d[2] + 7 * s.d[3]) * 4)); break; }
      case 'W': { struct w24 s = va_arg (ap, struct w24); h = mix (h, s.a[0] + 3 * s.a[1] + 5 * s.a[2] + 7 * s.a[3] + 11 * s.a[4] + 13 * s.a[5]); break; }
      case 'V': { v4si s = va_arg (ap, v4si); h = mix (h, s[0] + 3 * s[1] + 5 * s[2] + 7 * s[3]); break; }
      }
  return h;
}

long long vcall (const char *fmt, ...)
{
  va_list ap;
  long long r;
  va_start (ap, fmt);
  r = vsum (fmt, ap);
  va_end (ap);
  return r;
}

/* Fixed arguments before the variable ones: the named long long and double are in
   registers or on the stack, the variable ones follow.  */
long long vfix (int a, long long b, double c, const char *fmt, ...)
{
  va_list ap;
  long long r;
  va_start (ap, fmt);
  r = mix (mix (mix (1, a), b), (long long) (c * 4)) * 17 + vsum (fmt, ap);
  va_end (ap);
  return r;
}
