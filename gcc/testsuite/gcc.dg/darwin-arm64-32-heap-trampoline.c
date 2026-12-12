/* { dg-do run { target { arm64_32-*-darwin* aarch64_32-*-darwin* } } } */
/* { dg-options "-O2 -ftrampoline-impl=heap" } */

typedef int (*closure) (int);

static int __attribute__((noipa))
call (closure fn, int arg)
{
  return fn (arg);
}

static void __attribute__((noipa))
check (int value)
{
  int first (int arg) { return value + arg; }
  int second (int arg) { return value - arg; }

  closure a = first;
  closure b = second;

  if (a == b || call (a, 7) != value + 7 || call (b, 5) != value - 5)
    __builtin_abort ();

  value += 3;
  if (call (b, 2) != value - 2 || call (a, 4) != value + 4)
    __builtin_abort ();
}

int
main (void)
{
  check (37);
  check (91);
  return 0;
}
