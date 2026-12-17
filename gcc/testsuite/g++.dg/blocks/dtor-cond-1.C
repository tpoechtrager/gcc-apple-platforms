// A block literal in an operand of ?:, && or || that is not evaluated must not
// destroy the objects it would have captured, and one that is evaluated
// destroys them at the end of the scope.
// { dg-do run }
// { dg-require-effective-target blocks_runtime }

extern "C" void abort (void);

static int ctor, dtor;

struct S
{
  int v;
  S (int x) : v (x) { ctor++; }
  S (const S &o) : v (o.v) { ctor++; }
  ~S () { dtor++; }
};

static int
call (int (^b) ())
{
  return b ? b () : -1;
}

static bool
f (bool c)
{
  S s (1);
  int r1 = c ? call (^{ return s.v; }) : 0;
  int r2 = c && call (^{ return s.v; });
  int r3 = !c || call (^{ return s.v; });
  int (^b) () = c ? ^{ return s.v; } : (int (^) ()) 0;
  /* The literal lives until the end of the scope.  */
  int r4 = b ? b () : 0;
  return c ? r1 == 1 && r2 && r3 && r4 == 1 : !r1 && !r2 && r3 && !b && !r4;
}

int
main ()
{
  if (!f (false) || ctor != 1 || dtor != 1)
    abort ();
  if (!f (true) || ctor != 6 || dtor != 6)
    abort ();
  return 0;
}
