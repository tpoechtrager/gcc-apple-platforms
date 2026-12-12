/* __atomic_fetch_nand_8 of 32-bit ARM Darwin.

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

/* The compiler calls __atomic_fetch_nand_8 for a NAND on 8 bytes that it does
   not expand inline, also for __atomic_nand_fetch, which it makes of it.
   The libSystem of iOS 7.0 and later has the other __atomic_*_8 functions
   (compiler-rt), but not this one, and Clang does not call it: it loops over
   the compare and exchange function of libSystem.  This function does the
   same, so it works with the functions of libSystem and with those of
   libatomic8_pre7.a (see darwin-atomic-8-pre7.c), and a NAND uses the same
   lock as the other operations on an address that is not aligned.

   The compiler would replace calls of __atomic_load_8 and
   __atomic_compare_exchange_8 by the built-in functions, which expand
   inline for an 8-aligned address.  The assembler names avoid that (Darwin
   does not add the underscore to them).  */

#ifndef inhibit_libc

typedef unsigned long long u64;

extern u64 load_8 (volatile void *, int) __asm__ ("___atomic_load_8");
extern _Bool compare_exchange_8 (volatile void *, void *, u64, int, int)
  __asm__ ("___atomic_compare_exchange_8");

u64
__atomic_fetch_nand_8 (volatile void *ptr, u64 v, int model)
{
  u64 old = load_8 (ptr, __ATOMIC_SEQ_CST);
  (void) model;
  while (!compare_exchange_8 (ptr, &old, ~(old & v), __ATOMIC_SEQ_CST,
			      __ATOMIC_SEQ_CST))
    ;
  return old;
}

#endif /* inhibit_libc */
