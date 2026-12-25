// Block literals with a garbage collection at every chance.
// { dg-do compile { target c++11 } }
// { dg-options "--param ggc-min-expand=0 --param ggc-min-heapsize=0" }

typedef int (^B) (void);
int g (void *, int);
int h (B, B, B);

int gi = sizeof (^{ return 1; });
B file_block = ^{ return 3; };
int file_call = g (^{ return g (^{ return 4; }, 5); }, 6);

int
f (int x)
{
  int n = g (^{ return 1; }, 2);
  n += h (^{ return x; }, ^{ return g (^{ return x + 1; }, x); }, file_block);
  n += ({ g (^{ return x + 2; }, n); });
  return n + g (^{ __block int y = x; return g (^{ return y++; }, y); }, n);
}
