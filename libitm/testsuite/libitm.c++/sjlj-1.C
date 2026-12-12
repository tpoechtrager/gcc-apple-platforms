// { dg-do run }
// { dg-options "-fgnu-tm" }

// The cancelled transaction jumps over the frame of inner.  With SjLj
// exceptions, that frame stays registered with the unwinder, so the throw
// unwinds into it.  The destructor of Guard must not run then.

extern "C" void abort (void);

static int dtors;

struct Guard
{
  ~Guard () __attribute__ ((transaction_safe)) { dtors = dtors + 1; }
};

// Declared as possibly throwing, so that a call to it gives inner a cleanup
// and a function context.
void may_throw () __attribute__ ((transaction_pure, noinline));
void may_throw () { if (dtors < 0) throw 2; }

__attribute__ ((transaction_may_cancel_outer, noinline)) void
inner (int cancel)
{
  Guard g;
  may_throw ();
  if (cancel)
    __transaction_cancel [[outer]];
}

int
main ()
{
  __transaction_atomic [[outer]] { inner (1); }
  int before = dtors;
  try { throw 1; } catch (int) { }
  if (dtors != before)
    abort ();
  return 0;
}
