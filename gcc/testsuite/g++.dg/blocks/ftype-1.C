// A typedef name of a function type as the return type of a block literal
// gives the block the parameters of the function type, as in Clang.
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }

extern "C" void abort ();

typedef int ftype (int, char);
typedef int vtype (const char *, ...);
typedef int uftype ();

int
main ()
{
  ftype ^x = ^ftype { return 7; };
  int (^y) (int, char) = ^ftype { return 8; };
  vtype ^v = ^vtype { return 9; };
  uftype ^u = ^uftype { return 1; };
  if (x (1, 'a') != 7 || y (1, 'b') != 8 || v ("", 1, 2) != 9 || u () != 1)
    abort ();
  return 0;
}
