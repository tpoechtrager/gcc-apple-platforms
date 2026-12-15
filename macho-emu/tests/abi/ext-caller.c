#include <stdbool.h>
extern signed char rs (int); extern unsigned char ru (int); extern short rh (int);
extern unsigned short rhu (int); extern bool rb (int);
extern int as (signed char), au (unsigned char), ah (short), ahu (unsigned short), ab (bool);
extern int stk_s (int, int, int, int, signed char, unsigned char, short, unsigned short);
extern int sum8 (signed char, unsigned char, short, unsigned short, signed char, unsigned char, short, unsigned short);
int printf (const char *, ...);
static int bad;
#define CK(E, V) do { int r_ = (E); if (r_ != (V)) { printf ("%s: %d != %d\n", #E, r_, (int) (V)); bad++; } } while (0)
volatile int g = 0x12345680, g2 = 0x7ffffff1, g3 = 0x1234ffff, g4 = 0x00010100;
int main (void)
{
  int x = g, y = g2, z = g3, w = g4;
  CK (rs (x), -128); CK (ru (x), 0x80); CK (rh (x), 0x5680); CK (rhu (x), 0x5680);
  CK (rs (y), -15); CK (ru (y), 0xf1); CK (rh (y), -15); CK (rhu (y), 0xfff1);
  CK (rh (z), -1); CK (rhu (z), 0xffff); CK (rs (z), -1);
  CK (rb (w), 1); CK (rb (x), 0); CK (rb (0x100), 1);
  signed char sc = x; unsigned char uc = x; short sh = z; unsigned short us = z; bool bo = w;
  CK (as (sc), -128); CK (au (uc), 0x80); CK (ah (sh), -1); CK (ahu (us), 0xffff); CK (ab (bo), 1);
  CK (as (x), -128); CK (au (x), 0x80); CK (ah (z), -1); CK (ahu (z), 0xffff);
  CK (stk_s (1, 2, 3, 4, sc, uc, sh, us), (-128 + 1000 * 0x80) + (-1 + 100000 * 0xffff) - 10);
  CK (sum8 (sc, uc, sh, us, sc, uc, sh, us), 2 * (-128 + 0x80 - 1 + 0xffff));
  return bad != 0;
}
