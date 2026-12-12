// Test that the destructor of the thread freelist of mt_allocator.cc clears
// its pointer to the array that it frees.  A global container that uses
// __mt_alloc is destroyed after the freelist, and its deallocation reads
// that pointer.  The store is dead by -flifetime-dse unless it is volatile,
// and iOS returns the memory of a freed block of 32 KB to the system, so
// the read crashed.
// { dg-do compile }
// { dg-options "-O2 -std=gnu++11 -fdump-tree-optimized" }

#include "../../../../../libstdc++-v3/src/c++98/mt_allocator.cc"

// { dg-final { scan-tree-dump "volatile &\\)this_\[0-9\]+\\(D\\)\\] ={v} 0B" "optimized" } }
