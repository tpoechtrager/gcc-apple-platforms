/* Blocks with structure parameters and results, arrays of blocks, blocks in
   loops and nested blocks, an array that is captured and a global table of
   blocks.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */
/* { dg-additional-options "-Wall" } */

#include <Block.h>

extern void abort (void);
struct P { int x, y; double d; };
typedef struct P (^pb) (struct P);
int (^table[2]) (int) = { ^(int a) { return a + 1; }, ^(int a) { return a * 3; } };
int main (void)
{
  struct P base = { 1, 2, 3.5 };
  pb f = ^(struct P p) { struct P r = p; r.x += base.x; r.d *= 2; return r; };
  struct P q = f (base);
  int *(^pp) (int *) = ^int *(int *a) { return a; };
  int v = 7;
  void (^list[3]) (void);
  __block int acc = 0;
  for (int i = 0; i < 3; i++) list[i] = Block_copy (^{ acc += i; });
  for (int i = 0; i < 3; i++) { list[i] (); Block_release (list[i]); }
  int (^outer) (int) = ^(int a) { int (^in) (int) = ^(int b) { return a + b + v; }; return in (1); };
  int arr[3] = { 1, 2, 3 };
  int *parr = arr;
  int (^usearr) (void) = ^{ return parr[2]; };
  int r2 = 1 ? table[1] (2) : table[0] (2);
  char *(^s) (void) = ^{ return "str"; };
  if (q.x != 2 || q.y != 2 || q.d != 7.0 || *pp (&v) != 7 || acc != 3
      || outer (2) != 10 || usearr () != 3 || r2 != 6 || table[0] (5) != 6
      || s ()[0] != 's')
    abort ();
  return 0;
}
