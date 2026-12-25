/* Loads and stores of the limbs of a large _BitInt bit-field in a structure
   that is less aligned than a limb.  */
/* { dg-do run { target bitint575 } } */
/* { dg-options "-std=gnu23" } */
/* { dg-skip-if "" { ! run_expensive_tests }  { "*" } { "-O0" "-O2" } } */
/* { dg-skip-if "" { ! run_expensive_tests } { "-flto" } { "" } } */

struct S { _BitInt(156) a : 2; unsigned _BitInt(156) b : 135; _BitInt(156) c : 2; };
struct T { _BitInt(575) a : 2; unsigned _BitInt(575) b : 447; _BitInt(575) c : 2; };
struct __attribute__((packed)) U { char pad; struct S s[2]; char pad2; struct T t[2]; };

__attribute__((noipa)) void
store (struct U *p, unsigned _BitInt(135) x, unsigned _BitInt(447) y)
{
  p->s[0].b = x;
  p->s[1].b = x + 1;
  p->t[0].b = y;
  p->t[1].b = y + 1;
}

__attribute__((noipa)) void
load (struct U *p, unsigned _BitInt(135) *x, unsigned _BitInt(447) *y)
{
  x[0] = p->s[0].b;
  x[1] = p->s[1].b * p->s[0].b;
  y[0] = p->t[0].b;
  y[1] = p->t[1].b + p->t[0].b;
}

__attribute__((noipa)) int
equal (struct U *p, unsigned _BitInt(135) x, unsigned _BitInt(447) y)
{
  return p->s[0].b == x && p->t[0].b == y;
}

/* The elements of an array are only as aligned as the structure.  */
__attribute__((noipa)) void
use (struct S *p)
{
  __asm__ volatile ("" : : "r" (p) : "memory");
}

__attribute__((noipa)) void
array (void)
{
  struct S r[12];
  for (int i = 0; i < 12; ++i)
    {
      r[i].a = (i & 1) ? 1wb : -2wb;
      r[i].b = ((i & 1)
		? 14518714321960041107770649917088777022122uwb
		: 29037428643920082215541299834177554044245uwb);
      r[i].c = (i & 1) ? -2wb : 1wb;
    }
  use (r);
  for (int i = 0; i < 12; ++i)
    if (r[i].a != ((i & 1) ? 1wb : -2wb)
	|| r[i].b != ((i & 1)
		      ? 14518714321960041107770649917088777022122uwb
		      : 29037428643920082215541299834177554044245uwb)
	|| r[i].c != ((i & 1) ? -2wb : 1wb))
      __builtin_abort ();
}

int
main ()
{
  static union { struct U u; long long align; } v;
  unsigned _BitInt(135) x = 0x123456789abcdef0123456789abcdef01uwb;
  unsigned _BitInt(447) y = 0x123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdefuwb;
  unsigned _BitInt(135) rx[2];
  unsigned _BitInt(447) ry[2];
  for (int i = 0; i < 2; ++i)
    {
      v.u.s[i].a = 1;
      v.u.s[i].c = -2;
      v.u.t[i].a = -1;
      v.u.t[i].c = 1;
    }
  array ();
  store (&v.u, x, y);
  load (&v.u, rx, ry);
  if (rx[0] != x || rx[1] != (unsigned _BitInt(135)) (x + 1) * x
      || ry[0] != y || ry[1] != (unsigned _BitInt(447)) (y + y + 1)
      || !equal (&v.u, x, y))
    __builtin_abort ();
  for (int i = 0; i < 2; ++i)
    if (v.u.s[i].a != 1 || v.u.s[i].c != -2
	|| v.u.t[i].a != -1 || v.u.t[i].c != 1)
      __builtin_abort ();
}
