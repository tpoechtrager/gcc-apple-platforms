/* Test that -marm selects the ARM mode when Thumb-2 is the default.  */
/* { dg-do compile } */
/* { dg-options "-O1 -marm" } */

#ifdef __thumb__
# error "__thumb__"
#endif

int
f (int x)
{
  return x + 1;
}

/* { dg-final { scan-assembler "\\.code\[ \t\]+32" } } */
/* { dg-final { scan-assembler-not "\\.thumb_func" } } */
