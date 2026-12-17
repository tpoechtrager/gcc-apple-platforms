/* __block variables are shared by the block and the function, also after
   the block was copied; a block can call itself through a __block
   variable.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */
/* { dg-additional-options "-Wall" } */

#include <Block.h>

extern void abort (void);

struct S { int a; char b[5]; };

int
main (void)
{
  __block int counter = 0;
  void (^inc) (void) = ^{ counter++; };
  inc ();
  void (^copy) (void) = Block_copy (inc);
  copy ();
  inc ();
  if (counter != 3)
    abort ();
  Block_release (copy);

  __block int r = 0;
  __block void (^rec) (int) = ^(int n) { if (n > 0) { r += n; rec (n - 1); } };
  rec = Block_copy (rec);
  rec (4);
  if (r != 10)
    abort ();
  Block_release (rec);

  __block struct S t = { 1, "abcd" };
  ^{ t.a = 9; } ();
  if (t.a != 9 || t.b[3] != 'd')
    abort ();
  return 0;
}
