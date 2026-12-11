/* Test more live trampolines than one table holds (2047 slots), reuse of the
   slots after they are deleted, and nested functions as sort callbacks.  */
/* { dg-do run } */
/* { dg-options "-O1" } */

extern void abort (void);

typedef int (*fn) (int);

/* One trampoline per level of the recursion, all alive at the same time.  */
int __attribute__ ((noinline))
deep (int level, int limit)
{
  int local = level * 3;
  int inner (int a) { return a + local + level; }
  fn p = inner;
  int r = p (1);
  if (r != 1 + level * 4)
    abort ();
  if (level < limit)
    r += deep (level + 1, limit);
  /* The trampoline is still valid after the deeper levels returned.  */
  if (p (2) != 2 + level * 4)
    abort ();
  return r;
}

int __attribute__ ((noinline))
sum_to (int n)
{
  return n * (n + 1) / 2;
}

/* A sort with a callback that uses a variable of the outer function.  */
void __attribute__ ((noinline))
sort (int *a, int n, int (*cmp) (int, int))
{
  int i, j;
  for (i = 1; i < n; i++)
    for (j = i; j > 0 && cmp (a[j - 1], a[j]) > 0; j--)
      {
	int t = a[j]; a[j] = a[j - 1]; a[j - 1] = t;
      }
}

int __attribute__ ((noinline))
sorted (int dir)
{
  int a[40], i, calls = 0;
  int cmp (int x, int y) { calls++; return dir * (x - y); }
  for (i = 0; i < 40; i++)
    a[i] = (i * 17) % 40;
  sort (a, 40, cmp);
  for (i = 1; i < 40; i++)
    if (dir * (a[i - 1] - a[i]) > 0)
      abort ();
  return calls;
}

int
main (void)
{
  int i, total = 0;

  /* 5000 live trampolines: three tables.  */
  total = deep (1, 5000);
  if (total != 5000 + 4 * sum_to (5000))
    abort ();
  /* Everything is free again: the next ones reuse the same slots.  */
  for (i = 0; i < 3; i++)
    if (deep (1, 4100) != 4100 + 4 * sum_to (4100))
      abort ();
  if (sorted (1) == 0 || sorted (-1) == 0)
    abort ();
  return 0;
}
