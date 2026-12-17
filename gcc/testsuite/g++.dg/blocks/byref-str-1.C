// A __block pointer variable can be initialized with a string literal.
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }

extern "C" void abort ();
extern "C" int strcmp (const char *, const char *);

int
main ()
{
  __block const char *message = "HELLO";
  __block const char *m2 = 0;
  void (^b) () = ^{ m2 = message; };
  b ();
  if (strcmp (m2, "HELLO") != 0)
    abort ();
  return 0;
}
