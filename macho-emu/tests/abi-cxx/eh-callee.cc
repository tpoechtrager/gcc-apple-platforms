#include "eh.h"
int live; D::D (int i) : id (i) { live++; } D::D (const D &o) : id (o.id) { live++; } D::~D () { live--; }
static E2 the_e2;
void thr (int k)
{
  D d (1);
  switch (k)
    {
    case 1: throw 42;
    case 2: throw "text";
    case 3: { E2 e; e.x = 5; e.y = 6; throw e; }
    case 4: { E3 e; e.x = 7; e.z = 8; e.m = 9; throw e; }
    case 5: { Big b; b.b[199] = 3; b.d = 1.5; throw b; }
    case 6: the_e2.x = 11; throw static_cast<E2 *> (&the_e2);
    case 7: throw std::bad_alloc ();
    case 8: throw nullptr;
    case 9: throw D (4);
    }
}
int catcher (void (*f) (int), int k)
{
  D d (2);
  try { D e (3); f (k); CHECK (e.id == 3); return 0; }
  catch (int i) { return i; }
  catch (const char *s) { return s ? s[0] : 400; }
  catch (E1 &e) { return 100 + e.x; }
  catch (const Big &b) { return b.b[199] + (int) (b.d * 10) + b.dd.id; }
  catch (E1 *p) { return 200 + p->x; }
  catch (std::bad_alloc &) { return 300; }
  catch (decltype (nullptr)) { return 400; }
  catch (...) { return 500; }
}
void pass (void (*f) (int), int k) { D a (1); { D b (2); f (k); CHECK (b.id == 2); } f (k); }
int rethrow (void (*f) (int), int k)
{
  int r = 0;
  try { try { f (k); } catch (...) { r = 1; D d (3); throw; } }
  catch (int i) { r += i; } catch (E2 &e) { r += e.y; }
  return r;
}
int nested (int n)
{
  int r = 0;
  try { try { thr (1); } catch (int i) { r += i; try { thr (2); } catch (const char *s) { r += *s; } try { thr (n); } catch (int j) { r += j; } throw 1000; } }
  catch (int k) { r += k; }
  return r;
}
Ctor::Ctor (int n) : a (n), b (n) { if (n) throw n; }
struct FT { D d; FT (int n) try : d (n) { if (n) throw n; } catch (int) { throw 'x'; } };
int func_try (int n) { try { FT f (n); } catch (char c) { return c; } catch (int) { return -1; } return 0; }
int arr_count; AE::AE () { if (++arr_count == 4) throw 5; } AE::~AE () { arr_count -= 10; }
void arr (int n) { AE *p = new AE[n]; delete[] p; }
void noex (void (*f) (int), int k) noexcept { D d (1); f (k); }
double fpregs (void (*f) (int), int kind, double a, double b, int i, int j, int k, int l)
{
  double c = a * b, d = a + b; int m = i * j, n = k * l; double r = 0;
  for (int t = 0; t < 2; t++)
    try { f (kind); r += c; } catch (int x) { r += x + c - d + m - n + a / b + i + j + k + l; }
  return r + c + d + m + n + i + j + k + l;
}
int dyn (void (*f) (int), int n)
{
  int r = 0;
  for (int i = 1; i < n; i++)
    { char *p = (char *) __builtin_alloca (i * 16); p[0] = i; p[i * 16 - 1] = i;
      try { f (1); } catch (int x) { r += x + p[0] + p[i * 16 - 1]; } }
  return r;
}
int lambda (void (*f) (int), int k) { int c = 5; auto l = [&] () { D d (1); f (k); c = 7; }; try { l (); } catch (int i) { return i + c; } return c; }
struct UC { int *p; ~UC () { *p = std::uncaught_exception (); } };
int uncaught () { int v = 9; try { UC u = { &v }; thr (1); } catch (int) { v += 10 * std::uncaught_exception (); } return v; }
static int tries; struct TS { TS () { if (tries++ < 2) throw 3; } int v = 12; };
int statics (int) { for (int i = 0; i < 5; i++) try { static TS t; return t.v * 10 + i; } catch (int) {} return -1; }
int deep (void (*f) (int), int kind, int n) { D d (n); if (n) { int r = deep (f, kind, n - 1); CHECK (d.id == n); return r + 1; } f (kind); return 0; }
