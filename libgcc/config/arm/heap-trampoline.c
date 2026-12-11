/* Trampolines for nested functions without code generated at run time.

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

/* Trampoline table of arm Darwin: iOS does not run code made at run time,
   see darwin-tramp-table.h.  Two instructions per slot, ARM mode, for ARMv6
   and later, no movw/movt and no Thumb-2.  A slot at address A loads the
   chain into r12 (STATIC_CHAIN_REGNUM) and jumps to the function from the
   entry at A + 8 - 0x4000, so entry n is at offset 8 * (n + 1) of the data
   page.  Bit 0 of the function selects Thumb, like for bx.  r0-r3, r9 and
   lr stay as they are.  The offset 0x4000 + 8 cannot be encoded, so the last
   slot of the table is not used.  */

#ifndef inhibit_libc

#define TRAMP_SLOTS 2047
#define TRAMP_SLOT_SIZE 8
#define TRAMP_FIRST 8

#ifdef __thumb__
# define TRAMP_RESTORE_MODE ".code 16\n"
#else
# define TRAMP_RESTORE_MODE ""
#endif

/* All the slots are one atom with this label and the section has the
   attribute pure_instructions, like the code of __text.  The assembler
   mode is set and restored, because libgcc can be built for Thumb.  */
__asm__ (".section __TEXT,__tramp,regular,pure_instructions\n"
	 ".code 32\n"
	 ".p2align 14\n"
	 ".globl ___gcc_tramp_table\n"
	 ".private_extern ___gcc_tramp_table\n"
	 "___gcc_tramp_table:\n"
	 ".rept 2047\n"
	 "sub ip, pc, #16384\n"
	 "ldm ip, {ip, pc}\n"
	 ".endr\n"
	 ".long 0xe7f000f0\n"
	 ".long 0xe7f000f0\n"
	 ".text\n" TRAMP_RESTORE_MODE);

#include "../darwin-tramp-table.h"

#endif /* !inhibit_libc */
