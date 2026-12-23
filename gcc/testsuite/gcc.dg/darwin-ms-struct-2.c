/* Bit-fields that share a storage unit of an ms_struct must not overlap.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-options "-O0" } */

struct __attribute__((ms_struct)) S
{
  int m0 : 1;
  int m1 : 16;
  int m2 : 8;
  char m3;
};

struct S v = { .m1 = -1 };

__attribute__((noipa)) void
check (struct S *p, int m0, int m1, int m2)
{
  if (p->m0 != m0 || p->m1 != m1 || p->m2 != m2 || p->m3 != 0)
    __builtin_abort ();
}

int
main (void)
{
  struct S s = { 0 };

  check (&v, 0, -1, 0);
  s.m0 = -1;
  check (&s, -1, 0, 0);
  s.m1 = -1;
  check (&s, -1, -1, 0);
  s.m2 = -1;
  s.m1 = 0;
  check (&s, -1, 0, -1);
  return 0;
}
