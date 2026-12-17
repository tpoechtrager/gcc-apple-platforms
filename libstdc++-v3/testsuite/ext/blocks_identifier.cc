// { dg-do compile { target c++14 } }
// { dg-options "-fblocks" }

// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this library; see the file COPYING3.  If not see
// <http://www.gnu.org/licenses/>.

// With -fblocks, which is the default on Darwin, __block is a keyword.  The
// headers must not use it as an identifier.

#include <ext/mt_allocator.h>
#include <tr2/dynamic_bitset>
#include <experimental/io_context>

template class __gnu_cxx::__mt_alloc<int>;

void
test01 (std::tr2::dynamic_bitset<>& b)
{
  b.append (1ul);
}
