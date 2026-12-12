/* Test that an operation on an _Atomic long long through a pointer is
   expanded inline with ldrexd and strexd, as in Clang: C11 aligns the object
   to the alignment of its type, 8 here.  A member of a packed structure can
   be less aligned than its type, so the operation on it calls the
   library.  */
/* { dg-do compile { target { ! armv6*-*-darwin* } } } */
/* { dg-options "-O1 -std=gnu11" } */

struct S { int a; _Atomic long long b; };
struct __attribute__ ((packed)) P { char c; _Atomic long long b; };

long long load (_Atomic long long *p)
{ return *p; }
void store (_Atomic long long *p, long long v)
{ *p = v; }
long long add (_Atomic long long *p)
{ return *p += 1; }
long long member (struct S *s)
{ return s->b; }
long long exch (_Atomic long long *p, long long v)
{ return __atomic_exchange_n (p, v, __ATOMIC_SEQ_CST); }
long long packed_load (struct P *s)
{ return s->b; }
void packed_store (struct P *s, long long v)
{ s->b = v; }

/* { dg-final { scan-assembler-times "ldrexd" 5 } } */
/* { dg-final { scan-assembler-times "___atomic_load_8" 1 } } */
/* { dg-final { scan-assembler-times "___atomic_store_8" 1 } } */
/* { dg-final { scan-assembler-not "___atomic_(fetch|add|exchange)" } } */
