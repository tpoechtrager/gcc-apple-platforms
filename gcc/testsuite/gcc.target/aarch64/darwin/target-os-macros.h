/* Check the values seen by TargetConditionals.h.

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

#if !__has_extension(define_target_os_macros)
# error "missing define_target_os_macros"
#endif

enum { OSX, IOS, TV, WATCH, VISION };
enum { NATIVE, SIMULATOR, MACABI };

/* A missing macro must fail even when its expected value is zero.  */
#define CHECK(NAME, VALUE) _Static_assert (NAME == (VALUE), #NAME)

CHECK (TARGET_OS_MAC, 1);
CHECK (TARGET_OS_OSX, EXPECT_OS == OSX);
CHECK (TARGET_OS_IPHONE, EXPECT_OS != OSX);
CHECK (TARGET_OS_IOS, EXPECT_OS == IOS);
CHECK (TARGET_OS_TV, EXPECT_OS == TV);
CHECK (TARGET_OS_WATCH, EXPECT_OS == WATCH);
CHECK (TARGET_OS_NANO, EXPECT_OS == WATCH);
CHECK (TARGET_OS_VISION, EXPECT_OS == VISION);
CHECK (TARGET_OS_EMBEDDED, EXPECT_OS != OSX && EXPECT_ENV == NATIVE);
CHECK (TARGET_OS_SIMULATOR, EXPECT_ENV == SIMULATOR);
CHECK (TARGET_IPHONE_SIMULATOR, EXPECT_ENV == SIMULATOR);
CHECK (TARGET_OS_MACCATALYST, EXPECT_ENV == MACABI);
CHECK (TARGET_OS_UIKITFORMAC, EXPECT_ENV == MACABI);

CHECK (TARGET_OS_DRIVERKIT, 0);
CHECK (TARGET_OS_FIRMWARE, 0);
CHECK (TARGET_OS_LINUX, 0);
CHECK (TARGET_OS_UEFI, 0);
CHECK (TARGET_OS_UNIX, 0);
CHECK (TARGET_OS_WIN32, 0);
CHECK (TARGET_OS_WINDOWS, 0);
