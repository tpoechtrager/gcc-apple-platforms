/* Test the 8-byte atomic operations in the emulator: the values keep their
   upper 32 bits, and an _Atomic long long member is aligned to 8 like in
   Clang, so that ldrexd does not trap.  */
/* { dg-do run } */
/* { dg-options "-O1 -std=gnu11" } */

extern void abort (void);

struct S { char c; _Atomic long long x; _Atomic double d; };
struct S s;
long long g;

int main (void)
{
  if (((unsigned long) &s.x & 7) != 0 || ((unsigned long) &s.d & 7) != 0)
    abort ();
  __atomic_store_n (&s.x, 0x100000001LL, __ATOMIC_SEQ_CST);
  if (__atomic_fetch_add (&s.x, 0xffffffffLL, __ATOMIC_SEQ_CST)
      != 0x100000001LL)
    abort ();
  if (__atomic_load_n (&s.x, __ATOMIC_SEQ_CST) != 0x200000000LL)
    abort ();
  if (__atomic_exchange_n (&s.x, -2LL, __ATOMIC_SEQ_CST) != 0x200000000LL)
    abort ();
  long long e = -2LL;
  if (!__atomic_compare_exchange_n (&s.x, &e, 0x7fffffff00000001LL, 0,
				    __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
    abort ();
  e = 5;
  if (__atomic_compare_exchange_n (&s.x, &e, 6, 0, __ATOMIC_SEQ_CST,
				   __ATOMIC_SEQ_CST)
      || e != 0x7fffffff00000001LL)
    abort ();
  s.d = 1.5;
  if (s.d != 1.5)
    abort ();
  if (((unsigned long) &g & 7) != 0)
    abort ();
  if (__sync_fetch_and_add (&g, 3LL) != 0 || __sync_add_and_fetch (&g, 4LL) != 7)
    abort ();
  return 0;
}
