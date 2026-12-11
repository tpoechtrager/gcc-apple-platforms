/* Test that the code for armv6 has only instructions of armv6, which the
   assembler checks.  */
/* { dg-do assemble } */
/* { dg-options "-O2 -arch armv6" } */

struct bf { unsigned int a : 3, b : 9, c : 20; };
extern int ext;
static long long count;

int div (int a, int b) { return a / b + a % b; }
unsigned int get (struct bf *p) { return p->b; }
void set (struct bf *p, unsigned int x) { p->b = x; }
unsigned int rev (unsigned int x) { return __builtin_bswap32 (x); }
unsigned int constant (void) { return 0x12345678; }
int add (int *p) { return __atomic_add_fetch (p, 1, __ATOMIC_SEQ_CST); }
unsigned char addc (unsigned char *p) { return __sync_fetch_and_add (p, 1); }
long long *addr (void) { ext++; return &count; }
double fma (double a, double b, double c) { return __builtin_fma (a, b, c); }
double copy (double a, double b) { return __builtin_copysign (a, b); }
double mla (double a, double b, double c) { return a * b + c; }
long long fix (double d) { return (long long) d + (int) d; }
int sel (int a, int b) { return a < b ? 0x5555 : 0xabcd; }

int
sw (int x)
{
  switch (x)
    {
    case 0: return ext; case 1: return 21; case 2: return 32;
    case 3: return 43; case 4: return 54; case 5: return 65;
    case 6: return 76; case 7: return 87; case 8: return 98;
    default: return -1;
    }
}
