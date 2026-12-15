#include "eh.h"
static int term; static void on_term ();
extern "C" void exit (int);
static void mythrow (int k) { D d (9); thr (k); CHECK (d.id == 9); }
static int local_catch (int k)
{
  D d (8);
  try { pass (mythrow, k); return -1; } catch (int i) { return i; } catch (E3 &e) { return e.z; } catch (M1 &m) { return m.m; } catch (E2 &e) { return e.y; } catch (E2 *p) { return p->x; } catch (const D &x) { return x.id; } catch (std::exception &e) { return 77; }
}
static int loop (int n) { int s = 0; for (int i = 0; i < n; i++) { D d (i); try { if (i & 1) continue; mythrow (i % 4 ? 1 : 3); s += 1000; } catch (int x) { s += x; if (i > 20) break; } catch (E1 &e) { s += e.x; } } return s; }
int main ()
{
  CHECK (catcher (thr, 0) == 0 && catcher (mythrow, 0) == 0);
  int want[] = { 0, 42, 't', 105, 107, 19, 211, 300, 400, 500 };
  for (int round = 0; round < 3; round++)
    for (int k = 0; k < 10; k++) { int r = catcher (k & 1 ? mythrow : thr, k); if (r != want[k]) printf ("kind %d: %d\n", k, r); CHECK (r == want[k]); CHECK (live == 0); }
  int lw[] = { -1, 42, 0, 6, 8, 0, 11, 77, 0, 4 };
  for (int k = 0; k < 10; k++) if (lw[k]) { int r = local_catch (k); if (r != lw[k]) printf ("lkind %d: %d\n", k, r); CHECK (r == lw[k] && live == 0); }
  CHECK (rethrow (mythrow, 1) == 43 && rethrow (thr, 3) == 7 && rethrow (thr, 0) == 0 && live == 0);
  CHECK (nested (1) == 42 + 't' + 42 + 1000); CHECK (nested (0) == 42 + 't' + 1000);
  try { Ctor c (3); CHECK (0); } catch (int i) { CHECK (i == 3 && live == 0); } try { Member m (4); CHECK (0); } catch (int i) { CHECK (i == 4 && live == 0); } { Member m (0); CHECK (live == 3); } CHECK (live == 0);
  CHECK (func_try (3) == 'x' && func_try (0) == 0 && live == 0);
  try { arr (6); CHECK (0); } catch (int i) { CHECK (i == 5 && arr_count == 4 - 30); } arr_count = 0;
  try { AE *p = new AE[6]; CHECK (0); } catch (int i) { CHECK (i == 5 && arr_count == 4 - 30); }
  double fp = fpregs (mythrow, 1, 3, 4, 5, 6, 7, 8); CHECK (fp == 2 * (42 + 12 - 7 + 30 - 56 + .75 + 26) + 12 + 7 + 30 + 56 + 26); CHECK (fpregs (mythrow, 0, 3, 4, 5, 6, 7, 8) == 24 + 12 + 7 + 30 + 56 + 26);
  CHECK (dyn (mythrow, 5) == 4 * 42 + 2 * 10); CHECK (lambda (mythrow, 1) == 47 && lambda (mythrow, 0) == 7); CHECK (uncaught () == 1); CHECK (statics (0) == 122); CHECK (loop (10) == 3 * 5 + 2 * 42); CHECK (loop (100) > 0); CHECK (live == 0);
  try { deep (mythrow, 1, 50); CHECK (0); } catch (int i) { CHECK (i == 42 && live == 0); } CHECK (deep (mythrow, 0, 50) == 50);
  try { try { mythrow (3); } catch (E1 &e) { e.x = 99; throw; } } catch (E2 &e) { CHECK (e.x == 99 && e.y == 6); }
  std::set_terminate (on_term);
  noex (mythrow, 0); noex (mythrow, 1);
  return 1;
}
static void on_term () { try { throw; } catch (int i) { exit (i == 42 ? 0 : 3); } exit (2); }
