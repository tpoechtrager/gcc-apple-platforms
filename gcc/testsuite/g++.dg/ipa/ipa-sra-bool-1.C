// IPA-SRA must not make callers load a bool which the function reads only
// conditionally: the memory may hold a value other than 0 and 1.
// { dg-do run { target c++11 } }
// { dg-options "-O2 -fdump-ipa-sra-details" }

#include <new>

struct P
{
  int pad[8];
  struct { unsigned Cur; bool Explicit; } S;
  bool inIT () const { return S.Cur != ~0U; }
  __attribute__((noinline)) bool
  inImplicit () const { return inIT () && !S.Explicit; }
  __attribute__((noinline)) int flush ();
  __attribute__((noinline)) int other (int);
};

int cnt;

int
P::flush ()
{
  if (!inImplicit ())
    return 0;
  cnt++;
  return 1;
}

int
P::other (int x)
{
  if (inImplicit ())
    return x + cnt;
  return x;
}

__attribute__((noipa)) int
run (P *p)
{
  return p->flush () + p->other (0);
}

alignas (P) unsigned char buf[sizeof (P)];

int
main ()
{
  P *p = new (buf) P;
  __builtin_memset (&p->S.Explicit, 2, 1);
  p->S.Cur = ~0U;
  if (run (p))
    __builtin_abort ();
}

// { dg-final { scan-ipa-dump "Conditional load of a value" "sra" } }
