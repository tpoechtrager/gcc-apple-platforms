/* Test that the 8-byte atomic operations on an object that is known to be
   aligned to 8, such as a global variable or the member of a global
   structure with _Atomic long long, are expanded inline with ldrexd and
   strexd, as Clang does, and do not call __atomic_*_8 or __sync_*_8.  This is
   only so in Thumb-2 state, where the register pairs need no even number
   (armv6 has no Thumb-2 and -marm is not covered).  */
/* { dg-do compile { target { ! armv6*-*-darwin* } } } */
/* { dg-options "-O1 -std=gnu11" } */

struct S { char c; _Atomic long long x; };

_Atomic long long ga;
_Atomic unsigned long long gu;
_Atomic double gd;
long long gl;
struct S gs;

long long fetch_add (void)
{ return __atomic_fetch_add (&ga, 1, __ATOMIC_SEQ_CST); }
unsigned long long load (void)
{ return __atomic_load_n (&gu, __ATOMIC_SEQ_CST); }
double loadd (void)
{ return gd; }
void store (long long v)
{ __atomic_store_n (&ga, v, __ATOMIC_SEQ_CST); }
long long exchange (long long v)
{ return __atomic_exchange_n (&ga, v, __ATOMIC_SEQ_CST); }
int cas (long long *e, long long d)
{ return __atomic_compare_exchange_n (&ga, e, d, 0, __ATOMIC_SEQ_CST,
				      __ATOMIC_SEQ_CST); }
long long sync_add (void)
{ return __sync_fetch_and_add (&gl, 1); }
long long member (void)
{ return __atomic_fetch_or (&gs.x, 2, __ATOMIC_SEQ_CST); }

/* { dg-final { scan-assembler "ldrexd" } } */
/* { dg-final { scan-assembler "strexd" } } */
/* { dg-final { scan-assembler-not "___(atomic|sync)_" } } */
