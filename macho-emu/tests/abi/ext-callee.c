/* Results and arguments of small types: who extends them?  The values have
   garbage in the upper bits, as results of arithmetic.  */
#include <stdbool.h>
#define N __attribute__ ((noinline))
N signed char rs (int x) { return x; }
N unsigned char ru (int x) { return x; }
N short rh (int x) { return x; }
N unsigned short rhu (int x) { return x; }
N bool rb (int x) { return x & 0x100; }
N int as (signed char c) { return c; }
N int au (unsigned char c) { return c; }
N int ah (short c) { return c; }
N int ahu (unsigned short c) { return c; }
N int ab (bool c) { return c; }
/* The second argument is read with the declared type, the first
   is on the stack after four words.  */
N int stk_s (int a, int b, int c, int d, signed char e, unsigned char f, short g, unsigned short h)
{ return (e + 1000 * f) + (g + 100000 * h) - a - b - c - d; }
N int sum8 (signed char a, unsigned char b, short c, unsigned short d, signed char e, unsigned char f, short g, unsigned short h)
{ return a + b + c + d + e + f + g + h; }
