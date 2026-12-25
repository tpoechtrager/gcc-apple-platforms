/* Test that 8-byte atomic operations on memory that is not known to be
   aligned to 8 are not expanded with ldrexd and strexd, which trap on an
   address that is not a multiple of 8.  A long long has only 4 bytes
   alignment, so a member after an int is at offset 4.  Clang calls the
   library for these, and so does GCC.  */
/* { dg-do compile { target { ! armv6*-*-darwin* } } } */
/* { dg-options "-O1" } */

struct S { int a; long long b; };

long long sync_member (struct S *s)
{ return __sync_fetch_and_add (&s->b, 1); }
long long atomic_member (struct S *s)
{ return __atomic_load_n (&s->b, __ATOMIC_SEQ_CST); }
long long fetch_add (long long *p)
{ return __atomic_fetch_add (p, 1, __ATOMIC_SEQ_CST); }
void store (long long *p, long long v)
{ __atomic_store_n (p, v, __ATOMIC_SEQ_CST); }
long long exchange (long long *p, long long v)
{ return __atomic_exchange_n (p, v, __ATOMIC_SEQ_CST); }
int cas (long long *p, long long *e, long long d)
{ return __atomic_compare_exchange_n (p, e, d, 0, __ATOMIC_SEQ_CST,
				      __ATOMIC_SEQ_CST); }

/* { dg-final { scan-assembler-not "ldrexd" } } */
/* { dg-final { scan-assembler-not "strexd" } } */
/* { dg-final { scan-assembler "___sync_fetch_and_add_8" } } */
/* { dg-final { scan-assembler "___atomic_load_8" } } */
/* { dg-final { scan-assembler "___atomic_fetch_add_8" } } */
/* { dg-final { scan-assembler "___atomic_store_8" } } */
/* { dg-final { scan-assembler "___atomic_exchange_8" } } */
/* { dg-final { scan-assembler "___atomic_compare_exchange_8" } } */
