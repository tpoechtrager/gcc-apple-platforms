/* __atomic_*_8 of 32-bit ARM Darwin for deployment targets before iOS 7.0.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 3, or (at your option) any later
version.

GCC is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

Under Section 7 of GPL version 3, you are granted additional
permissions described in the GCC Runtime Library Exception, version
3.1, as published by the Free Software Foundation.

You should have received a copy of the GNU General Public License and
a copy of the GCC Runtime Library Exception along with this program;
see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
<http://www.gnu.org/licenses/>.  */

/* The compiler calls __atomic_*_8 for an 8-byte atomic operation that it does
   not expand inline (see darwin-atomic-8.c).  libSystem has them (compiler-rt)
   from iOS 7.0 on and hides them from an older deployment target, and the iOS
   4.2 SDK of armv6 has none.  This file is the archive libatomic8_pre7.a,
   which the driver links only for a deployment target before iOS 7.0, so that
   the linker takes the functions from libSystem from iOS 7.0 on, as it does
   for Clang.  Clang itself calls the general __atomic_load and
   __atomic_compare_exchange, not the _8 functions, for an address that is
   not aligned.  libSystem has no __atomic_*_fetch_8 (the compiler uses
   __atomic_fetch_*_8 for them) and no __atomic_fetch_nand_8 (see
   darwin-atomic-8-nand.c).

   Every function calls the __sync_*_8 functions of libgcc, which always
   link, so that all operations on an address that is not a multiple of 8
   use the one lock of libgcc.  Every operation is sequentially consistent,
   whatever the memory order is.  */

#ifndef inhibit_libc

typedef unsigned long long u64;

/* The libcalls of the compiler have other parameters than the built-in
   functions of the same names: __atomic_compare_exchange_8 has no WEAK
   parameter, and the pointer of __atomic_load_8 is not const.  */
#pragma GCC diagnostic ignored "-Wbuiltin-declaration-mismatch"

extern u64 __darwin_atomic_load_8 (volatile void *);
extern u64 __sync_lock_test_and_set_8 (volatile void *, u64);
extern u64 __sync_val_compare_and_swap_8 (volatile void *, u64, u64);

u64
__atomic_load_8 (volatile void *ptr, int model)
{
  (void) model;
  return __darwin_atomic_load_8 (ptr);
}

void
__atomic_store_8 (volatile void *ptr, u64 v, int model)
{
  (void) model;
  __sync_lock_test_and_set_8 (ptr, v);
}

u64
__atomic_exchange_8 (volatile void *ptr, u64 v, int model)
{
  (void) model;
  return __sync_lock_test_and_set_8 (ptr, v);
}

_Bool
__atomic_compare_exchange_8 (volatile void *ptr, void *expected, u64 desired,
			     int success, int failure)
{
  u64 e = *(u64 *) expected;
  u64 old = __sync_val_compare_and_swap_8 (ptr, e, desired);
  (void) success;
  (void) failure;
  if (old == e)
    return 1;
  *(u64 *) expected = old;
  return 0;
}

#define EXPR_add(old, v) ((old) + (v))
#define EXPR_sub(old, v) ((old) - (v))
#define EXPR_and(old, v) ((old) & (v))
#define EXPR_or(old, v) ((old) | (v))
#define EXPR_xor(old, v) ((old) ^ (v))

#define DEFINE_OPS(NAME)						\
  extern u64 __sync_fetch_and_##NAME##_8 (volatile void *, u64);	\
  u64									\
  __atomic_fetch_##NAME##_8 (volatile void *ptr, u64 v, int model)	\
  {									\
    (void) model;							\
    return __sync_fetch_and_##NAME##_8 (ptr, v);			\
  }									\
  u64									\
  __atomic_##NAME##_fetch_8 (volatile void *ptr, u64 v, int model)	\
  {									\
    (void) model;							\
    return EXPR_##NAME (__sync_fetch_and_##NAME##_8 (ptr, v), v);	\
  }

DEFINE_OPS (add)
DEFINE_OPS (sub)
DEFINE_OPS (and)
DEFINE_OPS (or)
DEFINE_OPS (xor)

/* __atomic_fetch_nand_8 is in libgcc.a (darwin-atomic-8-nand.c), because
   libSystem does not have it.  */
extern u64 __sync_nand_and_fetch_8 (volatile void *, u64);

u64
__atomic_nand_fetch_8 (volatile void *ptr, u64 v, int model)
{
  (void) model;
  return __sync_nand_and_fetch_8 (ptr, v);
}

#endif /* inhibit_libc */
