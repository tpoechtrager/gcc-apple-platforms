/* __fp16 as storage type: arguments, results, members, arrays, conversions.  */
#define N __attribute__ ((noinline))
struct H { __fp16 a; char c; __fp16 b; };
N float h2f (__fp16 x) { return x; }
N __fp16 f2h (float x) { return x; }
N __fp16 id16 (__fp16 x) { return x; }
N float sum3 (int a, __fp16 x, double d, __fp16 y, long long l, __fp16 z) { return a + x + (float) d + y + (float) l + z; }
N float in_struct (struct H s) { return s.a + s.b + s.c; }
N struct H mk (float a, float b) { struct H s; s.a = a; s.b = b; s.c = 7; return s; }
N float arr (const __fp16 *p, int n) { float s = 0; int i; for (i = 0; i < n; i++) s += p[i]; return s; }
N float stk (int a, int b, int c, int d, __fp16 x, __fp16 y) { return a + b + c + d + x + y; }
