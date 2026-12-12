// Test that std::atomic<long long> expands its operations inline with
// ldrexd and strexd, as Clang does, and does not call __atomic_*_8.  The
// member of __atomic_base is aligned to 8, which the operations through a
// pointer to the object use.
// { dg-do compile { target { ! armv6*-*-darwin* } } }
// { dg-options "-O2" }

#include <atomic>

long long load (std::atomic<long long> *p)
{ return p->load (); }
void store (std::atomic<long long> *p, long long v)
{ p->store (v); }
long long fetch_add (std::atomic<long long> *p)
{ return p->fetch_add (1); }
long long exchange (std::atomic<long long> *p, long long v)
{ return p->exchange (v); }
bool cas (std::atomic<long long> *p, long long &e, long long d)
{ return p->compare_exchange_strong (e, d); }
long long add_assign (std::atomic<long long> *p)
{ return *p += 3; }
unsigned long long vol (volatile std::atomic<unsigned long long> *p)
{ return p->fetch_or (1); }

// { dg-final { scan-assembler "ldrexd" } }
// { dg-final { scan-assembler "strexd" } }
// { dg-final { scan-assembler-not "___atomic_" } }
