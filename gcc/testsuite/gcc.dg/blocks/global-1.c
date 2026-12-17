/* Blocks without captures are global blocks, also at file scope.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */

#include <Block.h>

extern void abort (void);

static int (^twice) (int) = ^(int x) { return x * 2; };

static int (^
adder (int n)) (int)
{
  return Block_copy (^(int x) { return x + n; });
}

int
main (void)
{
  if (twice (21) != 42)
    abort ();
  int (^plus5) (int) = adder (5);
  if (plus5 (1) != 6)
    abort ();
  Block_release (plus5);
  char *(^str) (void) = ^{ return (char *) "hi"; };
  if (str ()[1] != 'i')
    abort ();
  return 0;
}
