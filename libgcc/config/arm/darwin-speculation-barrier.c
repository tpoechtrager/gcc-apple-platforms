/* The speculation barrier for processors before Armv7, which the compiler
   calls for __builtin_speculation_safe_value.

   Copyright (C) 2026 Free Software Foundation, Inc.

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

extern void __speculation_barrier (void);

void
__speculation_barrier (void)
{
#if __ARM_ARCH >= 7
  __asm__ volatile ("dsb sy\n\tisb" : : : "memory");
#else
  /* The CP15 forms of DSB and ISB, which Armv6 allows in user mode.  */
  __asm__ volatile ("mcr p15, 0, %0, c7, c10, 4\n\t"
		    "mcr p15, 0, %0, c7, c5, 4" : : "r" (0) : "memory");
#endif
}
