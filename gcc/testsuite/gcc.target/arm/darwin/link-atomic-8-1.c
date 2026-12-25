/* Test that a program with 8-byte atomic operations through a pointer links
   for the default deployment targets before iOS 7.0 (6.0 for armv7, 4.2 for
   armv6).  The compiler calls __atomic_*_8 and __sync_*_8 for them.  libSystem
   has the first only for iOS 7.0 and later (the iOS 4.2 SDK of armv6 has
   none), and never the second, so libgcc provides them.  The deployment
   target is explicit, because the one of a toolchain may be another.  */
/* { dg-do link { target { ! armv7k*-*-darwin* } } } */
/* { dg-options "-O1 -std=gnu11" } */
/* { dg-additional-options "-mios-version-min=4.2" { target armv6*-*-darwin* } } */
/* { dg-additional-options "-mios-version-min=6.0" { target { ! armv6*-*-darwin* } } } */
/* The objects of a libgcc that was built for a higher deployment target make
   the linker warn.  */
/* { dg-prune-output "was built for newer iOS version" } */

long long
atomics (long long *p, long long *e, long long v)
{
  long long r = __atomic_load_n (p, __ATOMIC_SEQ_CST);
  __atomic_store_n (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_exchange_n (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_compare_exchange_n (p, e, v, 0, __ATOMIC_SEQ_CST,
				    __ATOMIC_SEQ_CST);
  r += __atomic_fetch_add (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_fetch_sub (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_fetch_and (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_fetch_or (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_fetch_xor (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_fetch_nand (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_add_fetch (p, v, __ATOMIC_SEQ_CST);
  r += __atomic_nand_fetch (p, v, __ATOMIC_SEQ_CST);
  return r;
}

long long
syncs (long long *p, long long v)
{
  long long r = __sync_fetch_and_add (p, v);
  r += __sync_fetch_and_sub (p, v);
  r += __sync_fetch_and_and (p, v);
  r += __sync_fetch_and_or (p, v);
  r += __sync_fetch_and_xor (p, v);
  r += __sync_fetch_and_nand (p, v);
  r += __sync_add_and_fetch (p, v);
  r += __sync_sub_and_fetch (p, v);
  r += __sync_and_and_fetch (p, v);
  r += __sync_or_and_fetch (p, v);
  r += __sync_xor_and_fetch (p, v);
  r += __sync_nand_and_fetch (p, v);
  r += __sync_val_compare_and_swap (p, v, 1);
  r += __sync_bool_compare_and_swap (p, v, 1);
  r += __sync_lock_test_and_set (p, v);
  __sync_lock_release (p);
  return r;
}

int
main (void)
{
  long long x = 0, e = 0;
  return (int) (atomics (&x, &e, 1) + syncs (&x, 1));
}
