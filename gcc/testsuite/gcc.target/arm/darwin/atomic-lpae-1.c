/* 8-byte atomic loads on a CPU with LPAE are expanded to LDRD.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mthumb -march=armv7ve" } */

long long x;
_Alignas (8) long long y;

long long
load_relaxed (void)
{
  return __atomic_load_n (&y, __ATOMIC_RELAXED);
}

long long
load_seq_cst (void)
{
  return __atomic_load_n (&y, __ATOMIC_SEQ_CST);
}

void
store_seq_cst (long long v)
{
  __atomic_store_n (&y, v, __ATOMIC_SEQ_CST);
}

/* { dg-final { scan-assembler-times "\tldrd\tr\[0-9\]+, r\[0-9\]+" 2 } } */
