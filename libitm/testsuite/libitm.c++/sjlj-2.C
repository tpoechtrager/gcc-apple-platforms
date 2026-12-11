// { dg-do run }
// { dg-options "-fgnu-tm" }

// The transaction in middle is cancelled from inside body.  The jump must
// drop the function context of body, which is dead, and keep the one of
// middle, which is still running and catches the throw.  Destructors run in
// the transaction, where a cancel undoes their writes, so the count is enabled
// only outside of transactions.

extern "C" void abort (void);

static int armed;
static int dtors;

struct Guard
{
  ~Guard () __attribute__ ((transaction_safe)) { if (armed) dtors = dtors + 1; }
};

void may_throw () __attribute__ ((transaction_pure, noinline));
void may_throw () { if (dtors < 0) throw 2; }

void thrower () __attribute__ ((transaction_pure, noinline));
void thrower () { throw 1; }

__attribute__ ((transaction_may_cancel_outer, noinline)) void
cancel_outer ()
{
  __transaction_cancel [[outer]];
}

__attribute__ ((transaction_may_cancel_outer, noinline)) void
body ()
{
  Guard g;
  may_throw ();
  cancel_outer ();
}

void
middle ()
{
  Guard g;
  may_throw ();
  __transaction_atomic [[outer]] { body (); }
  armed = 1;
  try { thrower (); } catch (int) { }
}

int
main ()
{
  middle ();
  if (dtors != 1)
    abort ();
  return 0;
}
