/* Double precision and single precision arithmetic in the FP registers (d0-d7 are the arguments). */
static double mul(double a, double b) { return a * b + 0.25; }
static float fmix(float a, float b) { return a / b - 0.5f; }
int main(void)
{
  volatile double x = 1.5, y = 2.0;
  volatile float p = 3.0f, q = 4.0f;
  if (mul(x, y) != 3.25) return 1;
  if (fmix(p, q) != 0.25f) return 2;
  if ((int) (x * 10.0) != 15) return 3;
  return 0;
}
