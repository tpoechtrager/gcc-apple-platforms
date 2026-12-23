/* The bits above a _BitInt of more than 32 bits are undefined on Darwin,
   also in a function that uses a smaller _BitInt first.  */
/* { dg-do run { target { bitint && *-*-darwin* } } } */
/* { dg-options "-O0 -std=c23" } */

struct S { _BitInt(7) a; };
struct W { _BitInt(47) b; };

__attribute__ ((noipa)) long long
widen (struct S *s, struct W *w)
{
  _BitInt(7) a = s->a;
  long long r = w->b;
  return r + a;
}

int
main (void)
{
  union { unsigned long long r; struct W w; } u
    = { 0x7fff000000000000ULL | 42 };
  struct S s = { 1 };

  if (widen (&s, &u.w) != 43)
    __builtin_abort ();
  return 0;
}
