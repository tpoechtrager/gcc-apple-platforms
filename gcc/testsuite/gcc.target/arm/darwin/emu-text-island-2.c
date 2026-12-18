extern int far_fn (int);

int __attribute__ ((noinline))
near_fn (int x)
{
  return far_fn (x) + 1;
}
