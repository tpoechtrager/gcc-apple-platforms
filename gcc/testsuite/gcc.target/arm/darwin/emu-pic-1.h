/* Run the addresses of PIC: data, functions, labels, switch tables, the
   constant pool and the stack protector.  */

extern void abort (void);

int defined = 1;
static int local = 2;
int common __attribute__ ((common));
int weak __attribute__ ((weak)) = 3;
extern int hidden __attribute__ ((visibility ("hidden")));
int hidden = 4;
struct big { int pad[30000]; int x; } big;

int __attribute__ ((weak, noinline)) weakfn (void) { return 10; }
static int __attribute__ ((noinline)) localfn (int x) { return x + local; }
int __attribute__ ((noinline)) globalfn (int x) { return x - local; }

typedef int (*fn) (int);
static fn const table[] = { localfn, globalfn };
static const char *const names[] = { "a", "bc", "def" };
int *volatile pdef = &defined;

static int __attribute__ ((noinline, noclone))
sum (void)
{
  common = 5;
  big.x = 6;
  (&big)->pad[7] = 1;
  local++;
  int r = defined + local + common + weak + hidden + big.x + (*pdef)++;
  local--;
  return r;
}

static fn __attribute__ ((noinline, noclone))
pick (int i)
{
  return i == 0 ? localfn : i == 1 ? globalfn : table[i - 2];
}

static int __attribute__ ((noinline, noclone))
jump (int i)
{
  static void *const l[] = { &&a, &&b, &&c };
  void *p = i == 7 ? &&c : l[i];
  goto *p;
 a:
  return localfn (1);
 b:
  return weakfn ();
 c:
  return names[2][1];
}

static int __attribute__ ((noinline, noclone))
sw (int x)
{
  switch (x)
    {
    case 10: return localfn (3);
    case 11: return weakfn ();
    case 12: return defined;
    case 13: return globalfn (9);
    case 14: return common;
    case 15: return names[1][0];
    case 16: return local;
    }
  return -1;
}

static int __attribute__ ((noinline, noclone))
tail (int x)
{
  return globalfn (x + 1);
}

static double __attribute__ ((noinline, noclone))
pool (double x)
{
  return x * 3.140625 + 100.03125;
}

static int __attribute__ ((noinline, noclone))
loop (int n)
{
  int s = 0, i;
  for (i = 0; i < n; i++)
    s += names[i % 3][0] + (&big)->pad[7] + pick (i % 4) (i) + hidden;
  return s;
}

int
main (void)
{
  int i, s;

  if (sum () != 1 + 3 + 5 + 3 + 4 + 6 + 1 || defined != 2)
    abort ();
  for (i = 0; i < 4; i++)
    if (pick (i) (40) != ((i & 1) ? 38 : 42))
      abort ();
  if (jump (0) != 3 || jump (1) != 10 || jump (2) != 'e' || jump (7) != 'e')
    abort ();
  if (sw (10) != 5 || sw (11) != 10 || sw (12) != 2 || sw (13) != 7
      || sw (14) != 5 || sw (15) != 'b' || sw (16) != 2 || sw (17) != -1
      || sw (9) != -1)
    abort ();
  if (tail (5) != 4 || pool (2.0) != 106.3125)
    abort ();
  for (i = 0, s = 0; i < 12; i++)
    s += names[i % 3][0] + 1 + ((i & 1) ? i - 2 : i + 2) + 4;
  if (loop (12) != s)
    abort ();
  return 0;
}
