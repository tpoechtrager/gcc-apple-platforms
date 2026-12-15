struct H { __fp16 a; char c; __fp16 b; };
extern float h2f (__fp16); extern __fp16 f2h (float); extern __fp16 id16 (__fp16);
extern float sum3 (int, __fp16, double, __fp16, long long, __fp16);
extern float in_struct (struct H); extern struct H mk (float, float);
extern float arr (const __fp16 *, int); extern float stk (int, int, int, int, __fp16, __fp16);
int printf (const char *, ...);
static int bad;
#define CK(E, V) do { float r_ = (E); if (r_ != (V)) { printf ("%s: %f != %f\n", #E, r_, (float) (V)); bad++; } } while (0)
volatile float vf = 1.5f;
int main (void)
{
  __fp16 a = 1.5, b = -2.25, c = 100;
  float f = vf;
  __fp16 hs[4] = { 1, 2, 3, 4.5 };
  struct H s = { a, 3, b };
  CK (h2f (a), 1.5f); CK (h2f (f2h (f)), 1.5f); CK (h2f (id16 (b)), -2.25f);
  CK (sum3 (1, a, 2.5, b, 10, c), 1 + 1.5f + 2.5f - 2.25f + 10 + 100);
  CK (in_struct (s), 1.5f - 2.25f + 3); CK (mk (1.5f, 2.5f).a, 1.5f); CK (mk (1.5f, 2.5f).b, 2.5f); CK (mk (1, 2).c, 7);
  CK (arr (hs, 4), 10.5f); CK (stk (1, 2, 3, 4, a, b), 10 + 1.5f - 2.25f);
  CK (f2h (65504.0f), 65504.0f);
  return bad != 0;
}
