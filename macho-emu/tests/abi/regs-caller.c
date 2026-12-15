extern int magic_call (void (*) (void));
extern void churn (void);
extern int live (int, int, int, int, double, double, double, double);
int printf (const char *, ...);
int main (void)
{
  int bad = 0, n = magic_call (churn);
  if (n)
    { printf ("%d callee-saved registers changed\n", n); bad++; }
  int a = 3, b = 5, c = 7, d = 11, r = live (a, b, c, d, 1.5, 2.5, 3.5, 4.5);
  int v1 = a + 1, v2 = b * 3, v3 = c - 5, v4 = d ^ 0x55, v5 = a * b, v6 = c + d, v7 = a - d, v8 = b + c, v9 = a * c, v10 = b * d;
  int v11 = a + b + 11, v12 = c + d + 12, v13 = a ^ b ^ 13, v14 = c ^ d ^ 14, v15 = a - b + 15, v16 = c - d + 16, v17 = a * d + 17, v18 = b * c + 18;
  double e = 1.5, f = 2.5, g = 3.5, h = 4.5;
  int want = v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 + (int) (e * 2 + f + 1 + g - e + h * f + e + f + g + h - g);
  if (r != want)
    { printf ("live: %d != %d\n", r, want); bad++; }
  return bad;
}
