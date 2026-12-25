/* Integer division for arm-apple-darwin.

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

/* The compiler calls these functions for / and % of 32 bit integers, as
   the processors of iOS 6 have no divide instruction.  A division by zero
   gives 0, as the divide instruction of later processors does.  */

typedef unsigned int USItype;
typedef int SItype;

USItype __udivsi3 (USItype, USItype);
USItype __umodsi3 (USItype, USItype);
SItype __divsi3 (SItype, SItype);
SItype __modsi3 (SItype, SItype);

static USItype
uabs (SItype x)
{
  return x < 0 ? -(USItype) x : (USItype) x;
}

/* Shift and subtract.  Must not use / or %.  */

static USItype
udivmod (USItype n, USItype d, USItype *rem)
{
  USItype q = 0;

  if (d == 0)
    {
      *rem = 0;
      return 0;
    }
  if (d <= n)
    {
      int shift = __builtin_clz (d) - __builtin_clz (n);

      d <<= shift;
      for (; shift >= 0; shift--)
	{
	  q <<= 1;
	  if (n >= d)
	    {
	      n -= d;
	      q |= 1;
	    }
	  d >>= 1;
	}
    }
  *rem = n;
  return q;
}

USItype
__udivsi3 (USItype n, USItype d)
{
  USItype r;
  return udivmod (n, d, &r);
}

USItype
__umodsi3 (USItype n, USItype d)
{
  USItype r;
  udivmod (n, d, &r);
  return r;
}

SItype
__divsi3 (SItype n, SItype d)
{
  USItype r;
  USItype q = udivmod (uabs (n), uabs (d), &r);

  return (n < 0) != (d < 0) ? -q : q;
}

SItype
__modsi3 (SItype n, SItype d)
{
  USItype r;

  udivmod (uabs (n), uabs (d), &r);
  return n < 0 ? -r : r;
}
