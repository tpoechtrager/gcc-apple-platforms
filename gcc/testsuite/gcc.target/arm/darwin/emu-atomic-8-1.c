/* Test the 8-byte atomic functions of libgcc in the emulator, for an address
   that is a multiple of 8 (ldrexd and strexd) and for one that is not (a
   lock), with values that use the upper 32 bits.  */
/* { dg-do run { target { ! armv7k*-*-darwin* } } } */
/* { dg-options "-O1 -std=gnu11" } */

extern void abort (void);

#define CHECK(c) do { if (!(c)) abort (); } while (0)

#define V 0x100000003LL

__attribute__ ((noinline)) void
test (long long *p)
{
  long long e;

  __atomic_store_n (p, V, __ATOMIC_SEQ_CST);
  CHECK (__atomic_load_n (p, __ATOMIC_SEQ_CST) == V);
  CHECK (__atomic_exchange_n (p, 5, __ATOMIC_SEQ_CST) == V);
  e = 5;
  CHECK (__atomic_compare_exchange_n (p, &e, V, 0, __ATOMIC_SEQ_CST,
				      __ATOMIC_SEQ_CST));
  CHECK (*p == V);
  e = 7;
  CHECK (!__atomic_compare_exchange_n (p, &e, 1, 0, __ATOMIC_SEQ_CST,
				       __ATOMIC_SEQ_CST));
  CHECK (e == V && *p == V);

  CHECK (__atomic_fetch_add (p, 0xffffffffLL, __ATOMIC_SEQ_CST) == V);
  CHECK (*p == 0x200000002LL);
  CHECK (__atomic_fetch_sub (p, 0x100000003LL, __ATOMIC_SEQ_CST)
	 == 0x200000002LL);
  CHECK (*p == 0xffffffffLL);
  CHECK (__atomic_fetch_and (p, 0x1ffffff0fLL, __ATOMIC_SEQ_CST)
	 == 0xffffffffLL);
  CHECK (*p == 0xffffff0fLL);
  CHECK (__atomic_fetch_or (p, 0x300000000LL, __ATOMIC_SEQ_CST)
	 == 0xffffff0fLL);
  CHECK (*p == 0x3ffffff0fLL);
  CHECK (__atomic_fetch_xor (p, 0x100000001LL, __ATOMIC_SEQ_CST)
	 == 0x3ffffff0fLL);
  CHECK (*p == 0x2ffffff0eLL);
  CHECK (__atomic_fetch_nand (p, 0x2ffffffffLL, __ATOMIC_SEQ_CST)
	 == 0x2ffffff0eLL);
  CHECK (*p == ~0x2ffffff0eLL);
  CHECK (__atomic_add_fetch (p, 1, __ATOMIC_SEQ_CST) == ~0x2ffffff0eLL + 1);
  CHECK (__atomic_sub_fetch (p, 1, __ATOMIC_SEQ_CST) == ~0x2ffffff0eLL);

  *p = V;
  CHECK (__sync_fetch_and_add (p, 1) == V);
  CHECK (__sync_add_and_fetch (p, 1) == V + 2);
  CHECK (__sync_fetch_and_sub (p, 2) == V + 2);
  CHECK (__sync_sub_and_fetch (p, 1) == V - 1);
  CHECK (__sync_fetch_and_or (p, 0x400000000LL) == V - 1);
  CHECK (__sync_and_and_fetch (p, 0x4ffffffffLL) == 0x400000002LL);
  CHECK (__sync_xor_and_fetch (p, 0x400000000LL) == 2);
  CHECK (__sync_nand_and_fetch (p, 3) == ~2LL);
  CHECK (__sync_val_compare_and_swap (p, ~2LL, V) == ~2LL);
  CHECK (__sync_val_compare_and_swap (p, 0, 1) == V);
  CHECK (__sync_bool_compare_and_swap (p, V, 9));
  CHECK (!__sync_bool_compare_and_swap (p, V, 10) && *p == 9);
  CHECK (__sync_lock_test_and_set (p, V) == 9);
  __sync_lock_release (p);
  CHECK (*p == 0);
}

long long buf[3] __attribute__ ((aligned (8)));

int
main (void)
{
  test (buf);
  test ((long long *) ((char *) buf + 4));
  return 0;
}
