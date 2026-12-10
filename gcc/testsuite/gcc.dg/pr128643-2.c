/* PR middle-end/128643: int and long long values can overflow _Float16.  */
/* { dg-do compile { target inff } } */
/* { dg-require-effective-target float16 } */
/* { dg-options "-O2 -fdump-tree-optimized" } */
/* { dg-add-options float16 } */

int
foo (int x)
{
  return __builtin_isinf ((_Float16) x);
}

int
bar (long long x)
{
  return __builtin_isinf ((_Float16) x);
}

/* { dg-final { scan-tree-dump-not "return 0" "optimized" } } */
