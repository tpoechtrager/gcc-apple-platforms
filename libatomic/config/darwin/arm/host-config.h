/* Copyright (C) 2026 Free Software Foundation, Inc.

   This file is part of the GNU Atomic Library (libatomic).

   Libatomic is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.

   Libatomic is distributed in the hope that it will be useful, but WITHOUT ANY
   WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
   FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
   more details.

   Under Section 7 of GPL version 3, you are granted additional
   permissions described in the GCC Runtime Library Exception, version
   3.1, as published by the Free Software Foundation.

   You should have received a copy of the GNU General Public License and
   a copy of the GCC Runtime Library Exception along with this program;
   see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
   <http://www.gnu.org/licenses/>.  */

/* 32-bit Arm Darwin.  Clang expands an atomic operation on an 8-aligned
   8-byte object with LDREXD and STREXD, which a lock does not exclude.  So
   libatomic must not take its lock for such an object, also where the
   compiler does not count the operation as lock free (APCS, where the
   alignment of long long is 4).  __sync_val_compare_and_swap_8 of libgcc
   uses LDREXD and STREXD there.  The objects that are not 8-aligned keep
   the lock of libatomic.  */

#include_next <host-config.h>

#if N == 8 && !HAVE_ATOMIC_CAS_8
static inline bool
atomic_compare_exchange_n (UTYPE *mptr, UTYPE *eptr, UTYPE newval,
			   bool weak_p UNUSED, int sm UNUSED, int fm UNUSED)
{
  UTYPE oldval, expected = *eptr;

  if (((uintptr_t) mptr & 7) == 0)
    oldval = __sync_val_compare_and_swap (mptr, expected, newval);
  else
    {
      UWORD magic = protect_start (mptr);
      oldval = *mptr;
      if (oldval == expected)
	*mptr = newval;
      protect_end (mptr, magic);
    }

  *eptr = oldval;
  return oldval == expected;
}
# define atomic_compare_exchange_n atomic_compare_exchange_n
#endif
