/* A _Bool which a callee always reads must not be loaded by the callers of a
   function which calls it only conditionally.  */
/* { dg-do run } */
/* { dg-options "-O2 -fdump-ipa-sra-details" } */

struct P
{
  unsigned cur;
  _Bool explicit_;
};

int cnt;

static __attribute__((noinline)) int
implicit (struct P p)
{
  _Bool e = p.explicit_;
  cnt++;
  return !e;
}

static __attribute__((noinline)) int
flush (struct P p)
{
  if (p.cur != ~0U)
    return implicit (p);
  return 0;
}

__attribute__((noipa)) int
run (const struct P *p)
{
  return flush (*p);
}

struct P obj;

int
main (void)
{
  __builtin_memset (&obj, 2, sizeof obj);
  obj.cur = ~0U;
  if (run (&obj))
    __builtin_abort ();
  return 0;
}

/* { dg-final { scan-ipa-dump "propagated access does not use all bits of its mode" "sra" } } */
