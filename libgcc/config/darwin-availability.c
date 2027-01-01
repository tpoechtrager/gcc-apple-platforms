/* The runtime part of __builtin_available and @available on Darwin.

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

/* The functions have the names and the arguments of the ones of Clang's
   runtime library, so that objects of Clang link with libgcc as well.

   The system is asked with functions that every version of it has.  What
   is newer is looked up with dlsym, so that the link needs no SDK that
   lists it.  */

#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define HIDDEN __attribute__ ((__visibility__ ("hidden")))

int32_t __isPlatformVersionAtLeast (uint32_t, uint32_t, uint32_t,
				    uint32_t) HIDDEN;
int32_t __isOSVersionAtLeast (int32_t, int32_t, int32_t) HIDDEN;

/* The argument of _availability_version_check of libSystem, which macOS 10.15,
   iOS 13, tvOS 13 and watchOS 6 introduced.  A version is 0xMMMMmmss.  */
struct build_version
{
  uint32_t platform;
  uint32_t version;
};

typedef _Bool (*version_check_fn) (uint32_t, struct build_version *);

static version_check_fn version_check;
static pthread_once_t version_check_once = PTHREAD_ONCE_INIT;

static void
find_version_check (void)
{
  version_check
    = (version_check_fn) dlsym (RTLD_DEFAULT, "_availability_version_check");
}

/* The version of the system, for older systems and for
   __isOSVersionAtLeast.  It stays 0.0.0 if it cannot be read.  */
static int32_t os_version[3];
static pthread_once_t os_version_once = PTHREAD_ONCE_INIT;

/* Return the contents of the file PATH, which has at most SIZE bytes, in
   BUFFER and its length, or 0.  */

static long
read_file (const char *path, unsigned char *buffer, long size)
{
  int fd = open (path, O_RDONLY);
  if (fd < 0)
    return 0;

  long length = 0;
  while (length < size)
    {
      ssize_t n = read (fd, buffer + length, size - length);
      if (n <= 0)
	break;
      length += n;
    }
  close (fd);
  return length;
}

/* Store the version in the property list DATA of LENGTH bytes in os_version.
   The list can be XML or binary, so CoreFoundation reads it.  The program
   need not link it.  */

static void
parse_version_plist (const unsigned char *data, long length)
{
  void *cf = dlopen ("/System/Library/Frameworks/CoreFoundation.framework/"
		     "CoreFoundation", RTLD_LAZY);
  if (!cf)
    return;

  /* CoreFoundation's headers are not needed for these.  CFIndex and
     CFTypeID are long.  */
  const void *(*data_create) (const void *, const unsigned char *, long)
    = dlsym (cf, "CFDataCreate");
  const void *(*plist_create) (const void *, const void *, unsigned long,
			       void *, void *)
    = dlsym (cf, "CFPropertyListCreateWithData");
  /* Before macOS 10.6 and iOS 4.  */
  const void *(*xml_create) (const void *, const void *, unsigned long,
			     void *)
    = dlsym (cf, "CFPropertyListCreateFromXMLData");
  const void *(*string_create) (const void *, const char *, uint32_t)
    = dlsym (cf, "CFStringCreateWithCString");
  const void *(*dictionary_get) (const void *, const void *)
    = dlsym (cf, "CFDictionaryGetValue");
  unsigned long (*type_of) (const void *) = dlsym (cf, "CFGetTypeID");
  unsigned long (*string_type) (void) = dlsym (cf, "CFStringGetTypeID");
  unsigned long (*dictionary_type) (void)
    = dlsym (cf, "CFDictionaryGetTypeID");
  unsigned char (*get_c_string) (const void *, char *, long, uint32_t)
    = dlsym (cf, "CFStringGetCString");
  void (*release) (const void *) = dlsym (cf, "CFRelease");
  if (!data_create || (!plist_create && !xml_create) || !string_create
      || !dictionary_get || !type_of || !string_type || !dictionary_type
      || !get_c_string || !release)
    return;

  const uint32_t utf8 = 0x08000100;
  const void *bytes = data_create (NULL, data, length);
  if (!bytes)
    return;
  const void *plist = (plist_create
		       ? plist_create (NULL, bytes, 0, NULL, NULL)
		       : xml_create (NULL, bytes, 0, NULL));
  release (bytes);
  if (!plist)
    return;

  const void *key = string_create (NULL, "ProductVersion", utf8);
  const void *value = (key && type_of (plist) == dictionary_type ()
		       ? dictionary_get (plist, key) : NULL);
  char string[32];
  if (value && type_of (value) == string_type ()
      && get_c_string (value, string, sizeof string, utf8))
    {
      const char *p = string;
      for (int i = 0; i < 3; i++)
	{
	  char *end;
	  os_version[i] = strtol (p, &end, 10);
	  if (*end != '.')
	    break;
	  p = end + 1;
	}
    }
  if (key)
    release (key);
  release (plist);
}

static void
read_os_version (void)
{
  static const char name[] = "/System/Library/CoreServices/SystemVersion.plist";
  const char *path = name;

#ifdef __APPLE_EMBEDDED_SIMULATOR__
  /* The file of the simulated system, not the one of the Mac.  */
  const char *root = getenv ("IPHONE_SIMULATOR_ROOT");
  if (!root)
    return;
  char buffer[1024];
  size_t root_length = strlen (root);
  if (root_length > sizeof buffer - sizeof name)
    return;
  memcpy (buffer, root, root_length);
  memcpy (buffer + root_length, name, sizeof name);
  path = buffer;
#endif

  /* The file has a few hundred bytes.  */
  unsigned char data[4096];
  long length = read_file (path, data, sizeof data);
  if (length)
    parse_version_plist (data, length);
}

/* Whether the system has at least the version MAJOR.MINOR.SUBMINOR.  */

int32_t
__isOSVersionAtLeast (int32_t major, int32_t minor, int32_t subminor)
{
  pthread_once (&os_version_once, read_os_version);

  if (major != os_version[0])
    return major < os_version[0];
  if (minor != os_version[1])
    return minor < os_version[1];
  return subminor <= os_version[2];
}

/* The same, where PLATFORM is the number of the platform in Mach-O.  */

int32_t
__isPlatformVersionAtLeast (uint32_t platform, uint32_t major, uint32_t minor,
			    uint32_t subminor)
{
  pthread_once (&version_check_once, find_version_check);

  if (!version_check)
    return __isOSVersionAtLeast (major, minor, subminor);

  struct build_version version
    = { platform,
	(major & 0xffff) << 16 | (minor & 0xff) << 8 | (subminor & 0xff) };
  return version_check (1, &version);
}
