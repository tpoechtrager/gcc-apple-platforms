/* Walk the chain of the frame records through functions of several kinds.
   SIDE is a suffix for the names.  The file can be compiled twice, also by two
   compilers, with SIDE defined differently.  The file with main defines
   MAIN.  */

extern void abort (void);
typedef __builtin_va_list va_list;

#define CAT_(A, B) A##B
#define CAT(A, B) CAT_ (A, B)
#define FN(NAME) CAT (NAME, SIDE)

struct record { struct record *fp; void *ra; };

extern struct record *saved_fp[];
extern void *saved_ra[];
extern int depth;
extern double g;
extern void next (void);

#define RECORD								\
  saved_fp[depth] = __builtin_frame_address (0);			\
  saved_ra[depth++] = __builtin_return_address (0)

void __attribute__ ((noinline))
FN (plain_) (void)
{
  RECORD;
  next ();
  __asm__ volatile ("");
}

int __attribute__ ((noinline))
FN (regs_) (int a, int b, int c, int d, int e, int f)
{
  int v[6] = { a, b, c, d, e, f };
  RECORD;
  __asm__ volatile ("" : : : "r4", "r5", "r6", "r8", "r10", "r11");
  next ();
  if (v[0] != a || v[1] != b || v[2] != c || v[3] != d || v[4] != e
      || v[5] != f || e != 5 || f != 6)
    abort ();
  return a * b + c * d + e * f;
}

int __attribute__ ((noinline))
FN (variadic_) (int n, ...)
{
  va_list ap;
  int s = 0, i;
  RECORD;
  next ();
  __builtin_va_start (ap, n);
  for (i = 0; i < n; i++)
    s += __builtin_va_arg (ap, int);
  __builtin_va_end (ap);
  return s;
}

int __attribute__ ((noinline))
FN (dynamic_) (int n)
{
  char *p = __builtin_alloca (n);
  char a[64] __attribute__ ((aligned (64)));
  char *q = a;
  int i, s = 0;
  RECORD;
  for (i = 0; i < n; i++)
    p[i] = i;
  __asm__ volatile ("" : "+r" (q) : : "memory");
  if ((__UINTPTR_TYPE__) q & 63)
    abort ();
  q[63] = 1;
  next ();
  for (i = 0; i < n; i++)
    s += p[i];
  return s;
}

double __attribute__ ((noinline))
FN (fp_) (double a, double b)
{
  double c = a * b, d = a + b;
  RECORD;
  __asm__ volatile ("" : : : "r8", "d8", "d9", "d14");
  next ();
  return c - d + g;
}

int __attribute__ ((noinline))
FN (big_) (int n)
{
  int a[3000];
  RECORD;
  a[n] = n;
  a[2999] = n;
  next ();
  return a[n] + a[2999];
}

#ifdef MAIN
struct record *saved_fp[64];
void *saved_ra[64];
int depth;
double g = 1;
static int state, walked;

extern void plain_a (void), plain_b (void);
extern int regs_a (int, int, int, int, int, int);
extern int regs_b (int, int, int, int, int, int);
extern int variadic_a (int, ...), variadic_b (int, ...);
extern int dynamic_a (int), dynamic_b (int);
extern double fp_a (double, double), fp_b (double, double);
extern int big_a (int), big_b (int);

static void __attribute__ ((noinline))
walk (void)
{
  struct record *r = __builtin_frame_address (0);
  int i;

  RECORD;
  if (r != saved_fp[depth - 1])
    abort ();
  for (i = depth - 1; i >= 0; i--)
    {
      if (r != saved_fp[i] || r->ra != saved_ra[i])
	abort ();
      if (i && r->fp <= r)
	abort ();
      r = r->fp;
    }
  /* A function can find the return address of the function that called it.  */
  if (__builtin_return_address (1) != saved_ra[depth - 2]
      || __builtin_frame_address (1) != saved_fp[depth - 2])
    abort ();
  walked = 1;
}

void __attribute__ ((noinline))
next (void)
{
  RECORD;
  switch (state++)
    {
    case 0: plain_a (); break;
    case 1: plain_b (); break;
    case 2: if (regs_a (1, 2, 3, 4, 5, 6) != 44) abort (); break;
    case 3: if (regs_b (1, 2, 3, 4, 5, 6) != 44) abort (); break;
    case 4: if (variadic_a (5, 1, 2, 3, 4, 5) != 15) abort (); break;
    case 5: if (variadic_b (5, 1, 2, 3, 4, 5) != 15) abort (); break;
    case 6: if (dynamic_a (9) != 36) abort (); break;
    case 7: if (dynamic_b (9) != 36) abort (); break;
    case 8: if (fp_a (3, 5) != 8) abort (); break;
    case 9: if (fp_b (3, 5) != 8) abort (); break;
    case 10: if (big_a (9) != 18) abort (); break;
    case 11: if (big_b (9) != 18) abort (); break;
    default: walk (); break;
    }
  __asm__ volatile ("");
}

int
main (void)
{
  RECORD;
  next ();
  if (!walked)
    abort ();
  return 0;
}
#endif
