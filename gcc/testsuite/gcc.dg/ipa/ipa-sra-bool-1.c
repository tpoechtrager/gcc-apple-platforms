/* IPA-SRA must not make callers load a _Bool which the function reads only
   conditionally: the memory may hold a value other than 0 and 1.  */
/* { dg-do run } */
/* { dg-options "-O2 -fdump-ipa-sra-details" } */

struct P
{
  int pad[8];
  unsigned cur;
  _Bool explicit_;
};

static __attribute__((noinline)) _Bool
in_implicit (struct P p)
{
  return p.cur != ~0U && !p.explicit_;
}

int cnt;

static __attribute__((noinline)) int
flush (struct P p)
{
  if (!in_implicit (p))
    return 0;
  cnt++;
  return 1;
}

__attribute__((noipa)) int
run (struct P *p)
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

/* { dg-final { scan-ipa-dump "Conditional load of a value" "sra" } } */
