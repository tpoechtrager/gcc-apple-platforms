// The implicit declarations of operator new and delete are
// transaction_safe with -fgnu-tm.  A declaration without transaction_safe
// (as in libstdc++ when _GLIBCXX_USE_WEAK_REF is 0, e.g. on Darwin) must
// still redeclare them, so that __builtin_operator_new and
// __builtin_operator_delete select a replaceable global function.
// { dg-do compile { target c++11 } }
// { dg-options "-fgnu-tm -faligned-new" }

namespace std { enum class align_val_t : __SIZE_TYPE__ {}; }

void *operator new (__SIZE_TYPE__, std::align_val_t)
  __attribute__((externally_visible, alloc_size (1), alloc_align (2)));
void *operator new[] (__SIZE_TYPE__, std::align_val_t)
  __attribute__((externally_visible, alloc_size (1), alloc_align (2)));
void operator delete (void *, std::align_val_t) noexcept
  __attribute__((externally_visible));

void *
f (__SIZE_TYPE__ n)
{
  return __builtin_operator_new (n, std::align_val_t (16));
}

void
g (void *p)
{
  __builtin_operator_delete (p, std::align_val_t (16));
}
