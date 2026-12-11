/* Half-precision conversions of arm-apple-darwin under the names that the
   compiler and Clang use for them.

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

/* The half-precision format of this target is IEEE, and the conversions
   are in fp16.c.  The functions take and return the bit patterns, as the
   floating-point arguments of the soft-float ABI are in the integer
   registers anyway.  */

unsigned short __gnu_f2h_ieee (unsigned int);
unsigned int __gnu_h2f_ieee (unsigned short);
unsigned short __gnu_d2h_ieee (unsigned long long);

float __extendhfsf2 (unsigned short);
unsigned short __truncsfhf2 (float);
unsigned short __truncdfhf2 (double);

float
__extendhfsf2 (unsigned short a)
{
  union { unsigned int i; float f; } u;

  u.i = __gnu_h2f_ieee (a);
  return u.f;
}

unsigned short
__truncsfhf2 (float a)
{
  union { unsigned int i; float f; } u;

  u.f = a;
  return __gnu_f2h_ieee (u.i);
}

unsigned short
__truncdfhf2 (double a)
{
  union { unsigned long long i; double d; } u;

  u.d = a;
  return __gnu_d2h_ieee (u.i);
}
