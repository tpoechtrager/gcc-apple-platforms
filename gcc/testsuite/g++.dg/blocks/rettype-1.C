// The return type of a block literal can be a typedef name or a class name.
// { dg-do run }
// { dg-require-effective-target blocks_runtime }

extern "C" void abort (void);

struct A { int a; };
typedef A TA;
typedef int TI;
typedef int *TP;

int
main ()
{
  TA (^r) (void) = ^TA (void) { TA x = { 4 }; return x; };
  TI (^s) (void) = ^TI (void) { return 1; };
  A (^q) (void) = ^A (void) { A x = { 2 }; return x; };
  static int v;
  TP (^p) (void) = ^TP (void) { return &v; };
  int *(^p2) (void) = ^int *(void) { return &v; };
  if (r ().a != 4 || s () != 1 || q ().a != 2 || p () != &v || p2 () != &v)
    abort ();
  return 0;
}
