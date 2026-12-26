/* The conversions of _Float16 that libSystem provides on x86 Darwin.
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

/* Apple's libSystem and Clang pass the _Float16 argument of __extendhfsf2
   and the result of __truncsfhf2 and __truncdfhf2 as an integer.  libgcc
   follows, so that it does not matter which library a program uses.

   Older releases of GCC expect the results in %xmm0, so return them there
   as well.  Their arguments of __extendhfsf2 in %xmm0 cannot be supported
   on x86_64.  */

extern float __darwin_sse_extendhfsf2 (_Float16);
extern _Float16 __darwin_sse_truncsfhf2 (float);
extern _Float16 __darwin_sse_truncdfhf2 (double);

float __extendhfsf2 (unsigned int);
unsigned int __truncsfhf2 (float);
unsigned int __truncdfhf2 (double);

union hf
{
  _Float16 f;
  unsigned short i;
};

static inline __attribute__ ((always_inline)) unsigned int
return_in_both (_Float16 value)
{
  union hf x = { value };
  register unsigned int i __asm__ ("eax") = x.i;
  register _Float16 f __asm__ ("xmm0") = x.f;
  __asm__ volatile ("" : : "r" (i), "x" (f));
  return i;
}

float
__extendhfsf2 (unsigned int a)
{
  union hf x;
  x.i = a;
  return __darwin_sse_extendhfsf2 (x.f);
}

unsigned int
__truncsfhf2 (float a)
{
  return return_in_both (__darwin_sse_truncsfhf2 (a));
}

unsigned int
__truncdfhf2 (double a)
{
  return return_in_both (__darwin_sse_truncdfhf2 (a));
}
