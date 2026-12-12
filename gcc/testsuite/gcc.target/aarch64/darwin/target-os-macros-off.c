/* Leave the choice of platform to the SDK when requested.

   This file is part of GCC.

   GCC is free software; you can redistribute it and/or modify it under
   the terms of the GNU General Public License as published by the Free
   Software Foundation; either version 3, or (at your option) any later
   version.

   GCC is distributed in the hope that it will be useful, but WITHOUT ANY
   WARRANTY; without even the implied warranty of MERCHANTABILITY or
   FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
   for more details.

   You should have received a copy of the GNU General Public License
   along with GCC; see the file COPYING3.  If not see
   <http://www.gnu.org/licenses/>.  */

/* { dg-do preprocess } */
/* { dg-options "-mtargetos=ios15.0-macabi -fno-define-target-os-macros" } */

#if __has_extension(define_target_os_macros)
# error "unexpected define_target_os_macros"
#endif
#if defined (TARGET_OS_MAC) || defined (TARGET_OS_MACCATALYST) \
    || defined (TARGET_IPHONE_SIMULATOR)
# error "unexpected target macros"
#endif
