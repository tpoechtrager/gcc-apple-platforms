#include <stdbool.h>
extern signed char rs_garbage (void); extern unsigned char ru_garbage (void);
extern short rh_garbage (void); extern bool rb_garbage (void);
/* The argument is passed as it is: the caller must have extended it, signed or
   unsigned according to the type.  */
extern int echo_s (signed char);
extern int echo_u (unsigned char);
extern int echo_h (short);
extern int echo_b (bool);
int printf (const char *, ...);
static int bad;
#define CKX(E, V1, V2) do { int r_ = (E); __asm__ ("" : "+r" (r_)); if (r_ != (V1) && r_ != (V2)) { printf ("%s: %d\n", #E, r_); bad++; } } while (0)
#define CK(E, V) do { int r_ = (E); __asm__ ("" : "+r" (r_)); if (r_ != (V)) { printf ("%s: %d != %d\n", #E, r_, (int) (V)); bad++; } } while (0)
volatile int g = 0x12345680;
int main (void)
{
  /* The callee extends the result, the caller trusts it: GCC takes the register as it
     is, Clang at -O0 extends it again.  */
  CKX (rs_garbage (), -128, 0x12345680); CKX (ru_garbage (), 0xa5, 0x123456a5);
  CKX (rh_garbage (), -128, 0x1234ff80); CKX (rb_garbage (), 1, 0x12345601);
  int x = g;
  signed char sc = x; unsigned char uc = x; short sh = x; bool bo = x;
  CK (echo_s (sc), -128); CK (echo_u (uc), 0x80); CK (echo_h (sh), 0x5680); CK (echo_b (bo), 1);
  CK (echo_s (x), -128); CK (echo_u (x), 0x80);
  return bad != 0;
}
