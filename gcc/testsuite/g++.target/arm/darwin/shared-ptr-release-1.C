// Test that releasing a shared_ptr does not load both reference counts
// with one 8-byte atomic.  long long is 4-byte aligned here, so the counts
// after the vptr are only 4-byte aligned.  The call of __atomic_load_8
// then reached ldrexd in compiler-rt, which faults on such an address.
// { dg-do compile }
// { dg-options "-O2 -std=c++17" }

#include <memory>

struct S { int v; };

void
release (std::shared_ptr<S> &p)
{
  p.reset ();
}

// { dg-final { scan-assembler-not "___atomic_load_8" } }
// { dg-final { scan-assembler-not "ldrexd" } }
