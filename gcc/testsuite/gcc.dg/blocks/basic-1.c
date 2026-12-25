/* A block that captures a variable by copy, a block with and without
   parameters, nested blocks and Block_copy.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */
/* { dg-additional-options "-Wall" } */

#include <Block.h>

extern void abort (void);

typedef int (^binop) (int, int);

static int
apply (binop f, int a, int b)
{
  return f (a, b);
}

int
main (void)
{
  int k = 10;
  binop add = ^(int a, int b) { return a + b + k; };
  binop mul = ^int (int a, int b) { return a * b; };
  int (^five) (void) = ^{ return 5; };
  if (apply (add, 1, 2) != 13 || mul (6, 7) != 42 || five () != 5)
    abort ();
  binop c = Block_copy (add);
  k = 99;
  if (c (1, 1) != 12 || add (1, 1) != 12)
    abort ();
  Block_release (c);
  int (^outer) (int) = ^(int x) {
    int (^inner) (int) = ^(int y) { return x + y + k; };
    return inner (1);
  };
  if (outer (2) != 102)
    abort ();
  return 0;
}
