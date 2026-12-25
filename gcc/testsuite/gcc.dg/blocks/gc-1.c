/* Finishing the invoke function of a block literal does not collect garbage
   in the middle of an expression.  */
/* { dg-do compile } */
/* { dg-options "--param ggc-min-expand=0 --param ggc-min-heapsize=0" } */

typedef int (^B) (void);
int g (void *, int);
int h (B, B, B);

int gi = sizeof (^{ return 1; }) + sizeof (__typeof__ (^{ return 2; }));
B file_block = ^{ return 3; };
B file_nested = ^{ return g (^{ return 4; }, 5); };

int
f (int x)
{
  int n = g (^{ return 1; }, 2);
  n += h (^{ return x; }, ^{ return g (^{ return x + 1; }, x); }, file_block);
  n += ({ g (^{ return x + 2; }, n); });
  n += sizeof (^{ return x; }) + sizeof (__typeof__ (^{ return x; }));
  return n + g (^{ __block int y = x; return g (^{ return y++; }, y); }, n);
}
