/* Additional functions for the GCC driver on Darwin native.
   Copyright (C) 2006-2026 Free Software Foundation, Inc.
   Contributed by Apple Computer Inc.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3, or (at your option)
any later version.

GCC is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#include "config.h"
#include "libiberty.h"
#include "system.h"
#include "coretypes.h"
#include "tm.h"
#include "opts.h"
#include "diagnostic-core.h"

/* The targets that have a single architecture, for which -arch does not
   select -m32 or -m64.  */
#define DARWIN_SINGLE_ARCH (DARWIN_AARCH64 || DARWIN_ARM)

/* The platforms besides macOS, from darwin-platforms.def.  */
struct darwin_driver_platform
{
  const char *os;
  const char *environment;
  const char *option;
  int opt_index;
  const char *deploy_env;
  const char *sdk;
};

static const struct darwin_driver_platform darwin_driver_platforms[] = {
#define DEF_DARWIN_PLATFORM(ID, NUMBER, OS, ENVIRONMENT, OPTION, OPT, VAR, \
			    DEPLOY_ENV, SDK, MACRO, BUILD_VERSION, \
			    TLS_MIN) \
  { OS, ENVIRONMENT, OPTION, OPT_##OPT, DEPLOY_ENV, SDK },
#include "darwin-platforms.def"
#undef DEF_DARWIN_PLATFORM
};

static const darwin_driver_platform *darwin_sysroot_platform;
static const char *darwin_sysroot_platform_version;
/* Whether darwin_sysroot_platform_version is the default of the target, which
   an older SDK lowers.  */
static bool darwin_sysroot_default_version;
/* Whether the compiler is configured for a triple that names the platform,
   such as aarch64-apple-ios15.0.  The SDK then does not turn the device into
   the simulator, as with Clang.  */
static bool darwin_platform_triple;

/* Return the platform that OPT_INDEX selects, or NULL if it is not the option
   of a platform.  */

static const struct darwin_driver_platform *
darwin_driver_platform_for_option (int opt_index)
{
  for (const darwin_driver_platform &p : darwin_driver_platforms)
    if (p.opt_index == opt_index)
      return &p;
  return NULL;
}

/* Parse the argument of -mtargetos=, which has the form <os><version> or
   <os><version>-<environment>, such as ios13.1, tvos15-simulator or
   xros2-simulator.  Return the version, and set *PLATFORM to the platform
   besides macOS that it selects, or to NULL for macOS.  Return NULL if the
   argument is not valid.  Clang spells the OS of visionOS xros or
   visionos.  */

static const char *
darwin_parse_targetos (const char *arg,
		       const struct darwin_driver_platform **platform)
{
  size_t os_len = 0;
  while (ISALPHA (arg[os_len]))
    os_len++;

  size_t vers_len = os_len;
  while (ISDIGIT (arg[vers_len]) || arg[vers_len] == '.')
    vers_len++;
  if (os_len == 0 || vers_len == os_len)
    return NULL;

  const char *environment = "";
  if (arg[vers_len] == '-')
    environment = arg + vers_len + 1;
  else if (arg[vers_len] != '\0')
    return NULL;

  char *os = xstrndup (arg, os_len);
  if (strcmp (os, "visionos") == 0)
    os = xstrdup ("xros");

  *platform = NULL;
  bool found = false;
  if (strcmp (os, "macos") == 0 || strcmp (os, "macosx") == 0)
    found = *environment == '\0';
  else
    for (const darwin_driver_platform &p : darwin_driver_platforms)
      if (strcmp (p.os, os) == 0 && strcmp (p.environment, environment) == 0)
	{
	  *platform = &p;
	  found = true;
	  break;
	}
  free (os);
  return found ? xstrndup (arg + os_len, vers_len - os_len) : NULL;
}

/* Validate a version string (either given on the command line or, perhaps
   as MACOSX_DEPLOYMENT_TARGET or IPHONEOS_DEPLOYMENT_TARGET).  MACOS is true
   for a macOS version, which has the major numbers 10 to 99 and, for 10, a
   mandatory minor number.  Other platforms (iOS) accept any major number
   from 1 to 99.

   The specs %version-compare() function doesn't accept leading '0' on
   numbers so strip them out.  Do sanity checking here too.

   Return:
     * original string means it was OK and we didn't want to change it.
     * new string means it was OK but we rewrote it to avoid possible format
     problems.
     * NULL means we didn't like what we saw.
*/

static const char *
validate_version_min (const char *version_str, bool macos)
{
  size_t version_len;
  unsigned long major, minor = 0, tiny = 0;
  char *end;
  const char *old_version = version_str;
  bool need_rewrite = false;

  version_len = strlen (version_str);
  if (version_len < (macos ? 2 : 1)) /* The minimum would be 11 for macOS.  */
    return NULL;

  /* Version string must consist of digits and periods only.  */
  if (strspn (version_str, "0123456789.") != version_len)
    return NULL;

  if (!ISDIGIT (version_str[0]) || !ISDIGIT (version_str[version_len - 1]))
    return NULL;

  if (version_str[0] == '0')
    need_rewrite = true;

  major = strtoul (version_str, &end, 10);

  /* macOS 10 to 15 and 26 upwards are known.
     clang accepts up to 99.  */
  if (major < (macos ? 10 : 1) || major > 99)
    return NULL;

  /* Skip a separating period, if there's one.  */
  version_str = end + ((*end == '.') ? 1 : 0);

  if ((major > 10 || !macos) && *end != '\0' && !ISDIGIT (version_str[0]))
     /* For macOS 11+ and other platforms, we allow just the major number,
	but if the minor is there it must be numeric.  */
    return NULL;
  else if ((major > 10 || !macos) && *end == '\0')
    /* We will rewrite 11 =>  11.0.0.  */
    need_rewrite = true;
  else if (macos && major == 10
	   && (*end == '\0' || !ISDIGIT (version_str[0])))
    /* Otherwise, minor version components must be present and numeric.  */
    return NULL;

  /* If we have one or more leading zeros on a component, then rewrite the
     version string.  */
  if (*end != '\0' && version_str[0] == '0' && version_str[1] != '\0'
      && version_str[1] != '.')
    need_rewrite = true;

  minor = strtoul (version_str, &end, 10);
  version_str = end + ((*end == '.') ? 1 : 0);
  if (minor > 99)
    return NULL;

  /* If 'tiny' is present it must be numeric.  */
  if (*end != '\0' && !ISDIGIT (version_str[0]))
    return NULL;

  /* If we have one or more leading zeros on a component, then rewrite the
     version string.  */
  if (*end != '\0' && version_str[0] == '0'
      && version_str[1] != '\0')
    need_rewrite = true;

  tiny = strtoul (version_str, &end, 10);
  if (tiny > 99)
    return NULL;

  /* Version string must contain no more than three tokens.  */
  if (*end != '\0')
    return NULL;

  if (need_rewrite)
    {
      char *new_version;
      asprintf (&new_version, "%lu.%lu.%lu", major, minor, tiny);
      return new_version;
    }

  return old_version;
}

#ifndef CROSS_DIRECTORY_STRUCTURE
#include <sys/sysctl.h>
#include "xregex.h"

/* Determine the version of the running OS.
   We only look at the first two components (ignoring the patch one) and
   report NN.MM.0 where NN is currently either 10 or 11 and MM is the OS
   minor release number.
   If we can't parse what the kernel gives us, warn the user, and do nothing.  */

static char *
darwin_find_version_from_kernel (void)
{
  char osversion[32];
  size_t osversion_len = sizeof (osversion) - 1;
  static int osversion_name[2] = { CTL_KERN, KERN_OSRELEASE };
  int major_vers;
  char * version_p;
  char * new_flag;

  if (sysctl (osversion_name, ARRAY_SIZE (osversion_name), osversion,
	      &osversion_len, NULL, 0) == -1)
    {
      warning (0, "%<sysctl%> for %<kern.osversion%> failed: %m");
      return NULL;
    }

  /* Try to parse the first two parts of the OS version number.  Warn
     user and return if it doesn't make sense.  */
  if (! ISDIGIT (osversion[0]))
    goto parse_failed;
  major_vers = osversion[0] - '0';
  version_p = osversion + 1;
  if (ISDIGIT (*version_p))
    major_vers = major_vers * 10 + (*version_p++ - '0');
  if (*version_p++ != '.')
    goto parse_failed;

  /* The logic in this function needs to match the calculation
     of macos_min in gcc/config.gcc.  */
  if (major_vers >= 27)
    /* macOS 27 aligned version number with Darwin27.
       Apple clang doesn't include the minor version or the patch level
       in the object file, nor does it pass it to ld  */
    asprintf (&new_flag, "%d.00.00", major_vers);
  /* Darwin25 saw a transition to macOS 26.  */
  else if (major_vers >= 25)
    asprintf (&new_flag, "%d.00.00", major_vers + 1);
  /* Darwin20 saw a transition to macOS 11.  */
  else if (major_vers >= 20)
    asprintf (&new_flag, "%d.00.00", major_vers - 9);
  else if (major_vers - 4 <= 4)
    /* On 10.4 and earlier, the old linker is used which does not
       support three-component system versions.
       FIXME: we should not assume this - a newer linker could be used.  */
    asprintf (&new_flag, "10.%d", major_vers - 4);
  else
    /* Although the newer linker supports three-component system
       versions, there's no guarantee that the minor version component
       of the kernel and the system are the same. Apple's clang always
       uses 0 as the minor version: do the same.  */
    asprintf (&new_flag, "10.%d.0", major_vers - 4);

  return new_flag;

 parse_failed:
  warning (0, "could not understand %<kern.osversion%> %q.*s",
	   (int) osversion_len, osversion);
  return NULL;
}
#endif

/* When running on a Darwin system and using that system's headers and
   libraries, default the -mmacosx-version-min flag to be the version
   of the system on which the compiler is running.

   When building cross or native cross compilers, default to the OSX
   version of the target (as provided by the most specific target header
   included in tm.h).  This may be overridden by setting the flag explicitly
   (or by the MACOSX_DEPLOYMENT_TARGET environment).  */

static const char *
darwin_default_min_version (void)
{
  /* Try to retrieve the deployment target from the environment.  */
  const char *new_flag = getenv ("MACOSX_DEPLOYMENT_TARGET");

  /* Apparently, an empty string for MACOSX_DEPLOYMENT_TARGET means
     "use the default".  Or, possibly "use 10.1".  We choose
     to ignore the environment variable, as if it was never set.  */
  if (new_flag == NULL || new_flag[0] == 0)
#ifndef CROSS_DIRECTORY_STRUCTURE
    /* Try to find the version from the kernel, if we fail - we print a
       message and give up.  */
    new_flag = darwin_find_version_from_kernel ();
#else
    /* For cross-compilers, default to a minimum version determined by
       the configuration. */
    new_flag = DEF_MIN_OSX_VERSION;
#endif /* CROSS_DIRECTORY_STRUCTURE */

  if (new_flag != NULL)
    {
      const char *checked = validate_version_min (new_flag, true);
      if (checked == NULL)
	{
	  warning (0, "could not understand version %qs", new_flag);
	  return NULL;
	}
      new_flag = xstrndup (checked, strlen (checked));
    }
  return new_flag;
}

/* See if we can find the sysroot from the SDKROOT environment variable.  */

static const char *
maybe_get_sysroot_from_sdkroot ()
{
  const char *maybe_sysroot = getenv ("SDKROOT");

  /* We'll use the same rules as the clang driver, for compatibility.
     1) The path must be absolute
     2) Ignore "/", that is the default anyway and we do not want the
	sysroot semantics to be applied to it.
     3) It must exist (actually, we'll check it's readable too).  */

   if (maybe_sysroot  == NULL
       || *maybe_sysroot != '/'
       || strlen (maybe_sysroot) == 1
       || access (maybe_sysroot, R_OK) == -1)
    return NULL;

  return xstrndup (maybe_sysroot, strlen (maybe_sysroot));
}

/* Return the version of the SDK in the directory SYSROOT according to its name,
   such as iPhoneOS11.4.sdk, or NULL, and set *SIMULATOR like
   darwin_read_sdk_settings.  The SDKs of Xcode 9 and older, which are the ones
   with 32-bit iOS, have no SDKSettings.json.  */

static const char *
darwin_sdk_version_from_name (const char *sysroot,
			      const struct darwin_driver_platform **simulator)
{
  size_t len = strlen (sysroot);
  while (len > 0 && IS_DIR_SEPARATOR (sysroot[len - 1]))
    len--;
  if (len < 4 || strncmp (sysroot + len - 4, ".sdk", 4) != 0)
    return NULL;

  char *path = xstrndup (sysroot, len - 4);
  const char *name = lbasename (path);
  const char *start = name + strcspn (name, "0123456789");
  const char *version = NULL;
  if (*start != '\0' && start[strspn (start, "0123456789.")] == '\0')
    {
      /* The result may be the argument.  */
      version = validate_version_min (xstrdup (start), false);
      for (const darwin_driver_platform &p : darwin_driver_platforms)
	if (strcmp (p.environment, "simulator") == 0
	    && strncasecmp (name, p.sdk, strlen (p.sdk)) == 0)
	  *simulator = &p;
    }
  free (path);
  return version;
}

/* Read the SDKSettings.json of the SDK in the directory SYSROOT.  Return the
   "Version" of the SDK, or NULL if there is none, and set *SIMULATOR to the
   simulator platform whose SDK it is according to the "CanonicalName", such as
   iphonesimulator27.2, or to NULL.  Clang reads the version of the SDK from
   the same file.  With CATALYST, the SDK is one of macOS, and the version
   that Mac Catalyst has for it is the one that "VersionMap" maps it to.  */

static const char *
darwin_read_sdk_settings (const char *sysroot,
			  const struct darwin_driver_platform **simulator,
			  bool catalyst)
{
  *simulator = NULL;

  char *path = concat (sysroot, "/SDKSettings.json", NULL);
  FILE *file = fopen (path, "r");
  free (path);
  if (file == NULL)
    return catalyst ? NULL : darwin_sdk_version_from_name (sysroot, simulator);

  /* The file of an SDK is a few kilobytes up to some ten kilobytes.  */
  char *buf = XNEWVEC (char, 1 << 20);
  size_t len = fread (buf, 1, (1 << 20) - 1, file);
  fclose (file);
  buf[len] = '\0';

  const char *name = strstr (buf, "\"CanonicalName\":\"");
  if (name != NULL)
    {
      name += strlen ("\"CanonicalName\":\"");
      for (const darwin_driver_platform &p : darwin_driver_platforms)
	if (strcmp (p.environment, "simulator") == 0
	    && startswith (name, p.sdk))
	  *simulator = &p;
    }

  const char *version = NULL;
  const char *key = "\"Version\":\"";
  const char *start = strstr (buf, key);
  if (start != NULL)
    {
      start += strlen (key);
      size_t version_len = strspn (start, "0123456789.");
      if (version_len > 0 && start[version_len] == '"')
	{
	  char *copy = xstrndup (start, version_len);
	  if (catalyst)
	    {
	      /* "macOS_iOSMac":{"15.0":"18.0",...}  */
	      const char *map = strstr (buf, "\"macOS_iOSMac\":{");
	      char *key_str = concat ("\"", copy, "\":\"", NULL);
	      const char *mapped = map ? strstr (map, key_str) : NULL;
	      if (mapped != NULL)
		{
		  mapped += strlen (key_str);
		  size_t mapped_len = strspn (mapped, "0123456789.");
		  if (mapped_len > 0 && mapped[mapped_len] == '"')
		    {
		      free (copy);
		      copy = xstrndup (mapped, mapped_len);
		    }
		}
	      free (key_str);
	    }
	  version = validate_version_min (copy, false);
	  if (version == copy)
	    copy = NULL;
	  free (copy);
	}
    }
  free (buf);
  return version;
}

/* Return whether the version A is lower than the version B.  */

static bool
darwin_version_less (const char *a, const char *b)
{
  while (*a || *b)
    {
      char *end_a, *end_b;
      unsigned long na = strtoul (a, &end_a, 10);
      unsigned long nb = strtoul (b, &end_b, 10);
      if (na != nb)
	return na < nb;
      a = *end_a == '.' ? end_a + 1 : end_a;
      b = *end_b == '.' ? end_b + 1 : end_b;
    }
  return false;
}

/* Apply SDK settings after the driver has resolved the configured sysroot.  */

const char *
darwin_sysroot_sdk_options (int argc, const char **argv)
{
  if (argc != 1 || !darwin_sysroot_platform)
    return NULL;

  const darwin_driver_platform *simulator;
  const char *version
    = darwin_read_sdk_settings (argv[0], &simulator,
				strcmp (darwin_sysroot_platform->environment,
					"macabi") == 0);
  /* Like the default of Clang, which is the version of the SDK, the default
     of the target is not above the version of the SDK.  */
  const char *platform_version = darwin_sysroot_platform_version;
  if (darwin_sysroot_default_version && version
      && darwin_version_less (version, platform_version))
    platform_version = version;
  const char *options = "";
  if (simulator && !darwin_platform_triple
      && darwin_sysroot_platform->environment[0] == '\0'
      && strcmp (simulator->os, darwin_sysroot_platform->os) == 0)
    options = concat ("%<", darwin_sysroot_platform->option + 1, "=* ",
		      simulator->option, "=", platform_version, " ", NULL);
  else if (platform_version != darwin_sysroot_platform_version)
    options = concat ("%<", darwin_sysroot_platform->option + 1, "=* ",
		      darwin_sysroot_platform->option, "=", platform_version,
		      " ", NULL);
  if (version)
    return concat (options, "-target_sdk_version=", version, NULL);
  return *options ? options : NULL;
}

/* Handle the deduction of m32/m64 from -arch flags and the interactions
   between them (i.e. try to warn a user who thinks that they have a driver
   that can produce multi-slice "FAT" outputs with more than one arch).
   Default the -mmacosx-version-min flag, which requires a system call on
   native hosts.  */

void
darwin_driver_init (unsigned int *decoded_options_count,
		    struct cl_decoded_option **decoded_options)
{
  unsigned int i;
  bool seenX86 = false;
  bool seenX86_64 = false;
  bool seenPPC = false;
  bool seenPPC64 = false;
  bool seenArm64 = false;
#if DARWIN_AARCH64
  bool seenArm64_32 = false;
  /* The value of the last -mabi=, LP64 if there is none.  */
  int abi = AARCH64_ABI_LP64;
  bool seenLP64 = false;
#endif
#if DARWIN_ARM
  const char *arm_march = NULL;
  bool seenArmCpu = false;
  bool seenArmv7s = false;
  bool seenArmv7k = false;
#endif
#if !DARWIN_SINGLE_ARCH
  bool seenM32 = false;
  bool seenM64 = false;
  bool appendM32 = false;
  bool appendM64 = false;
#endif
  const char *vers_string = NULL;
  /* The deployment target of a platform besides macOS, and the platform.  A
     -mmacosx-version-min= still sets the macOS level that the specs compare
     against, but the platform options select the platform.  */
  const char *platform_vers_string = NULL;
  /* Whether platform_vers_string is the default of the target.  */
  bool default_platform_version = false;
  const struct darwin_driver_platform *platform = NULL;
  bool seen_version_min = false;
  bool seen_sysroot_p = false;
  const char *isysroot = NULL;
  const char *sysroot = NULL;
  bool noexport_p = true;

  /* The JIT runs the driver more than once in a process.  */
  darwin_sysroot_platform = NULL;

  for (i = 1; i < *decoded_options_count; i++)
    {
      if ((*decoded_options)[i].errors & CL_ERR_MISSING_ARG)
	continue;

      switch ((*decoded_options)[i].opt_index)
	{
	case OPT_arch:
	  /* Support provision of a single -arch xxxx flag as a means of
	     specifying the sub-target/multi-lib.  Translate this into -m32/64
	     as appropriate.  */
	  if (!strcmp ((*decoded_options)[i].arg, "i386"))
	    seenX86 = true;
	  else if (!strcmp ((*decoded_options)[i].arg, "x86_64"))
	    seenX86_64 = true;
	  else if (!strcmp ((*decoded_options)[i].arg, "ppc"))
	    seenPPC = true;
	  else if (!strcmp ((*decoded_options)[i].arg, "ppc64"))
	    seenPPC64 = true;
	  else if (!strcmp ((*decoded_options)[i].arg, "arm64"))
	    seenArm64 = true;
#if DARWIN_AARCH64
	  else if (!strcmp ((*decoded_options)[i].arg, "arm64_32"))
	    seenArm64_32 = true;
#endif
#if DARWIN_ARM
	  else if (!strcmp ((*decoded_options)[i].arg, "armv6"))
	    arm_march = "armv6k+fp";
	  else if (!strcmp ((*decoded_options)[i].arg, "armv7"))
	    arm_march = "armv7-a+simd";
	  else if (!strcmp ((*decoded_options)[i].arg, "armv7s"))
	    seenArmv7s = true;
	  else if (!strcmp ((*decoded_options)[i].arg, "armv7k"))
	    seenArmv7k = true;
#endif
	  else
	    error ("this compiler does not support %qs",
		   (*decoded_options)[i].arg);
	  /* Now we've examined it, drop the -arch arg.  */
	  if (*decoded_options_count > i) {
	    memmove (*decoded_options + i,
		     *decoded_options + i + 1,
		     ((*decoded_options_count - i - 1)
		      * sizeof (struct cl_decoded_option)));
	  }
	  --i;
	  --*decoded_options_count;
	  break;
#if DARWIN_AARCH64
	case OPT_mabi_:
	  /* Leave an invalid value for the driver to report.  A target option
	     is for the wrong language here.  */
	  if ((*decoded_options)[i].errors & ~CL_ERR_WRONG_LANG)
	    break;
	  abi = (*decoded_options)[i].value;
	  seenLP64 |= abi == AARCH64_ABI_LP64;
	  /* One -mabi= is appended below.  */
	  if (*decoded_options_count > i)
	    memmove (*decoded_options + i,
		     *decoded_options + i + 1,
		     ((*decoded_options_count - i - 1)
		      * sizeof (struct cl_decoded_option)));
	  --i;
	  --*decoded_options_count;
	  break;
#endif
#if DARWIN_ARM
	case OPT_march_:
	case OPT_mcpu_:
	  seenArmCpu = true;
	  break;
#endif

#if !DARWIN_SINGLE_ARCH
	case OPT_m32:
	  seenM32 = true;
	  break;

	case OPT_m64:
	  seenM64 = true;
	  break;
#endif

	case OPT_mmacosx_version_min_:
	  seen_version_min = true;
	  vers_string =
	    validate_version_min ((*decoded_options)[i].arg, true);
	  if (vers_string == NULL)
	    warning (0, "%qs is not valid for %<-mmacosx-version-min%>",
		     (*decoded_options)[i].arg);
	  else if (vers_string == (*decoded_options)[i].arg)
	    vers_string = xstrndup ((*decoded_options)[i].arg, 32);
	  /* Now we've examined it, and verified/re-written, put it to
	     one side and append later.  */
	  if (*decoded_options_count > i) {
	    memmove (*decoded_options + i,
		     *decoded_options + i + 1,
		     ((*decoded_options_count - i - 1)
		      * sizeof (struct cl_decoded_option)));
	  }
	  --i;
	  --*decoded_options_count;
	  break;

	case OPT_mtargetos_:
	  {
	    const darwin_driver_platform *p;
	    const char *vers
	      = darwin_parse_targetos ((*decoded_options)[i].arg, &p);
	    if (vers == NULL)
	      {
		error ("invalid value %qs of %<-mtargetos%>",
		       (*decoded_options)[i].arg);
		/* Drop the option.  */
		if (*decoded_options_count > i)
		  memmove (*decoded_options + i,
			   *decoded_options + i + 1,
			   ((*decoded_options_count - i - 1)
			    * sizeof (struct cl_decoded_option)));
		--*decoded_options_count;
	      }
	    else
	      {
		/* The option of macOS does not select the platform of the
		   earlier options, so -mtargetos=macos has to.  */
		if (!p)
		  {
		    platform = NULL;
		    platform_vers_string = NULL;
		  }
		/* Handle the option that Clang has for the platform
		   instead.  */
		generate_option (p ? p->opt_index : OPT_mmacosx_version_min_,
				 vers, 1, CL_DRIVER, &(*decoded_options)[i]);
	      }
	    --i;
	  }
	  break;

	case OPT__sysroot_:
	  seen_sysroot_p = true;
	  sysroot = (*decoded_options)[i].arg;
	  break;

	case OPT_isysroot:
	  seen_sysroot_p = true;
	  isysroot = (*decoded_options)[i].arg;
	  break;

	case OPT_Xlinker:
	case OPT_Wl_:
	  gcc_checking_assert ((*decoded_options)[i].arg);
	  if (startswith ((*decoded_options)[i].arg, "-exported_symbol"))
	    noexport_p = false;
	  break;

	case OPT_ObjC:
	  (*decoded_options)[i].opt_index = OPT_x;
	  (*decoded_options)[i].arg = "objective-c";
	  break;

	case OPT_ObjC__:
	  (*decoded_options)[i].opt_index = OPT_x;
	  (*decoded_options)[i].arg = "objective-c++";
	  break;

	default:
	  if (const darwin_driver_platform *p
	      = darwin_driver_platform_for_option
		  ((*decoded_options)[i].opt_index))
	    {
	      const char *checked
		= validate_version_min ((*decoded_options)[i].arg, false);
	      if (checked == NULL)
		{
		  warning (0, "%qs is not valid for %qs",
			   (*decoded_options)[i].arg, p->option);
		  platform_vers_string = NULL;
		  platform = NULL;
		}
	      else
		{
		  /* The last platform option wins.  */
		  platform_vers_string = xstrdup (checked);
		  platform = p;
		}
	      /* Like -mmacosx-version-min=, put the option to one side and
		 append the normalized version later.  */
	      if (*decoded_options_count > i)
		memmove (*decoded_options + i,
			 *decoded_options + i + 1,
			 ((*decoded_options_count - i - 1)
			  * sizeof (struct cl_decoded_option)));
	      --i;
	      --*decoded_options_count;
	    }
	  break;
	}
    }

  /* Turn -arch xxxx into the appropriate -m32/-m64 flag.
     If the User tried to specify multiple arch flags (which is possible with
     some Darwin compilers) warn that this mode is not supported by this
     compiler.  We take arch specifiers that agree with the default multilib
     as the first choice and reject others.  */
  /* TODO: determine if these warnings would better be errors.  */
#if DARWIN_X86
  if (seenPPC || seenPPC64)
    warning (0, "this compiler does not support PowerPC"
		" (%<-arch%> option ignored)");
  if (seenArm64)
    warning (0, "this compiler does not support Arm64"
		" (%<-arch%> option ignored)");
  if (seenX86)
    {
      if (seenX86_64 || seenM64)
	{
	  const char *op = (seenX86_64 ? "-arch x86_64" : "-m64");
	  warning (0, "%qs conflicts with %<-arch i386%> (%qs ignored)",
		   op, op);
	}
      if (! seenM32) /* Add -m32 if the User didn't. */
	appendM32 = true;
    }
  else if (seenX86_64)
    {
      if (seenM32)
	warning (0, "%<-m32%> conflicts with %<-arch x86_64%>"
		    " (%<-m32%> ignored)");
      if (! seenM64) /* Add -m64 if the User didn't. */
	appendM64 = true;
    }
#elif DARWIN_PPC
  if (seenX86 || seenX86_64)
    warning (0, "this compiler does not support x86"
		" (%<-arch%> option ignored)");
  if (seenArm64)
    warning (0, "this compiler does not support Arm64"
		" (%<-arch%> option ignored)");
  if (seenPPC)
    {
      if (seenPPC64 || seenM64)
	{
	  const char *op = (seenPPC64 ? "-arch ppc64" : "-m64");
	  warning (0, "%qs conflicts with %<-arch ppc%> (%qs ignored)",
		   op, op);
	}
      if (! seenM32) /* Add -m32 if the User didn't. */
	appendM32 = true;
    }
  else if (seenPPC64)
    {
      if (seenM32)
	warning (0, "%<-m32%> conflicts with %<-arch ppc64%>"
		    " (%<-m32%> ignored)");
      if (! seenM64) /* Add -m64 if the User didn't. */
	appendM64 = true;
    }
#elif DARWIN_AARCH64 || DARWIN_ARM
#if DARWIN_ARM
  if (seenArm64)
    warning (0, "this compiler does not support Arm64"
		" (%<-arch%> option ignored)");
#endif
  if (seenPPC || seenPPC64)
    warning (0, "this compiler does not support PowerPC"
		" (%<-arch%> option ignored)");
  if (seenX86 || seenX86_64)
    warning (0, "this compiler does not support x86"
		" (%<-arch%> option ignored)");
#endif

#if DARWIN_AARCH64
  /* Decide about the ABI here: -mabi= has no Negative, so cc1 would use the
     last one while a spec matches any of them.  */
  if (seenArm64_32 && seenArm64)
    error ("%<-arch arm64%> conflicts with %<-arch arm64_32%>");
  else if (seenArm64 && abi == AARCH64_ABI_ILP32)
    error ("%<-arch arm64%> conflicts with %<-mabi=ilp32%>");
#ifdef DARWIN_ARM64_32
  /* A spec rejects LP64.  An error here would come before the diagnostic
     options take effect.  */
  const bool ilp32 = true;
  abi = seenLP64 ? AARCH64_ABI_LP64 : AARCH64_ABI_ILP32;
#else
  if (seenArm64_32 && !seenArm64 && seenLP64 && abi == AARCH64_ABI_LP64)
    error ("%<-arch arm64_32%> conflicts with %<-mabi=lp64%>");
  const bool ilp32 = seenArm64_32 || abi == AARCH64_ABI_ILP32;
  abi = ilp32 ? AARCH64_ABI_ILP32 : AARCH64_ABI_LP64;
#endif
#endif

#if DARWIN_ARM
  /* -arch selects the architecture.  The assembler and the linker get the name
     from the spec for -march=.  */
  if (arm_march != NULL && !seenArmCpu)
    {
      ++*decoded_options_count;
      *decoded_options = XRESIZEVEC (struct cl_decoded_option,
				     *decoded_options,
				     *decoded_options_count);
      generate_option (OPT_march_, arm_march, 1, CL_DRIVER,
		       &(*decoded_options)[*decoded_options_count - 1]);
    }

  /* -arch armv7s selects the CPU swift, which has the architecture armv7s and
     the tuning of the Cortex-A15.  */
  if (seenArmv7s && !seenArmCpu)
    {
      ++*decoded_options_count;
      *decoded_options = XRESIZEVEC (struct cl_decoded_option,
				     *decoded_options,
				     *decoded_options_count);
      generate_option (OPT_mcpu_, "swift", 1, CL_DRIVER,
		       &(*decoded_options)[*decoded_options_count - 1]);
    }

  /* armv7k is the Cortex-A7 of the Apple Watch with the ABI that Clang calls
     aapcs16, and the hard-float VFPv4 and NEON.  */
  if (seenArmv7k)
    {
      static const struct { int opt; const char *arg; } armv7k_opts[] = {
	{ OPT_mabi_, "aapcs16" },
	{ OPT_mfloat_abi_, "hard" },
	{ OPT_mfpu_, "neon-vfpv4" },
	{ OPT_mcpu_, "cortex-a7" }
      };
      for (const auto &o : armv7k_opts)
	{
	  if (o.opt == OPT_mcpu_ && seenArmCpu)
	    continue;
	  ++*decoded_options_count;
	  *decoded_options = XRESIZEVEC (struct cl_decoded_option,
					 *decoded_options,
					 *decoded_options_count);
	  generate_option (o.opt, o.arg, 1, CL_DRIVER,
			   &(*decoded_options)[*decoded_options_count - 1]);
	}
    }
#endif

  /* If there is nothing else on the command line, do not add sysroot etc.  */
  if (*decoded_options_count <= 1)
    return;

#if DARWIN_AARCH64
  ++*decoded_options_count;
  *decoded_options = XRESIZEVEC (struct cl_decoded_option,
				 *decoded_options,
				 *decoded_options_count);
  generate_option (OPT_mabi_, abi == AARCH64_ABI_ILP32 ? "ilp32" : "lp64",
		   abi, CL_DRIVER,
		   &(*decoded_options)[*decoded_options_count - 1]);
#endif

#if !DARWIN_SINGLE_ARCH
  if (appendM32 || appendM64)
    {
      ++*decoded_options_count;
      *decoded_options = XRESIZEVEC (struct cl_decoded_option,
				     *decoded_options,
				     *decoded_options_count);
      generate_option (appendM32 ? OPT_m32 : OPT_m64, NULL, 1, CL_DRIVER,
		       &(*decoded_options)[*decoded_options_count - 1]);
    }
#endif

  if (!seen_sysroot_p)
    {
      /* We will pick up an SDKROOT if we didn't specify a sysroot and treat
	 it as overriding any configure-time --with-sysroot.  */
       const char *sdkroot = maybe_get_sysroot_from_sdkroot ();
       if (sdkroot)
	{
	  ++*decoded_options_count;
	  *decoded_options = XRESIZEVEC (struct cl_decoded_option,
					 *decoded_options,
					 *decoded_options_count);
	  generate_option (OPT__sysroot_, sdkroot, 1, CL_DRIVER,
			   &(*decoded_options)[*decoded_options_count - 1]);
	  sysroot = sdkroot;
	}
    }

  /* Like the Apple tools, let the deployment target in the environment select
     the platform when the command line names none.  This is needed for tools
     like libtool, that do not pass the compiler flags on to the link step.  A
     MACOSX_DEPLOYMENT_TARGET in the environment keeps the default macOS.  */
  const char *macos_target = getenv ("MACOSX_DEPLOYMENT_TARGET");
#ifdef DARWIN_CONFIGURED_TARGET
  /* A triple with a platform, such as arm64_32-apple-watchos, keeps that
     platform.  Only the variable of this platform is read, and it only sets
     the version; a simulator reads the variable of its device, and Mac
     Catalyst none.  Clang ignores all of the variables in this case.  */
  const darwin_driver_platform *configured_platform;
  const char *configured_version
    = darwin_parse_targetos (DARWIN_CONFIGURED_TARGET, &configured_platform);
  if (configured_version && configured_platform)
    macos_target = NULL;
  darwin_platform_triple = configured_version != NULL;
  /* As with Clang, the option of the device, such as -mios-version-min=,
     only sets the version for a simulator triple.  */
  if (platform && configured_version && configured_platform
      && strcmp (configured_platform->environment, "simulator") == 0
      && platform->environment[0] == '\0'
      && strcmp (platform->os, configured_platform->os) == 0)
    platform = configured_platform;
#endif
  if (!platform && !seen_version_min)
    {
      const char *env_target = NULL;
      if (!(macos_target && macos_target[0]))
	for (const darwin_driver_platform &p : darwin_driver_platforms)
	  {
#ifdef DARWIN_CONFIGURED_TARGET
	    if (configured_version
		&& (!configured_platform
		    || strcmp (p.os, configured_platform->os) != 0
		    || strcmp (configured_platform->environment, "macabi") == 0))
	      continue;
#endif
	    const char *target = p.deploy_env ? getenv (p.deploy_env) : NULL;
	    if (!target || !target[0])
	      continue;

	    /* Like Clang, accept only one of the variables.  */
	    if (platform)
	      {
		error ("conflicting deployment targets, both %qs and %qs are "
		       "present in environment", env_target, target);
		break;
	      }

	    const char *checked = validate_version_min (target, false);
	    if (checked == NULL)
	      warning (0, "could not understand version %qs", target);
	    else
	      {
		platform_vers_string = xstrdup (checked);
		platform = &p;
#ifdef DARWIN_CONFIGURED_TARGET
		if (configured_version)
		  platform = configured_platform;
#endif
		env_target = target;
	      }
	  }
    }

#ifdef DARWIN_CONFIGURED_TARGET
  if (!platform && !seen_version_min && !(macos_target && macos_target[0]))
    {
      const char *configured = DARWIN_CONFIGURED_TARGET;
      if (configured_version)
	configured_version = validate_version_min (configured_version,
						   !configured_platform);
      if (configured_version)
	{
	  if (configured_platform)
	    {
	      platform = configured_platform;
	      platform_vers_string = configured_version;
#ifdef DARWIN_CONFIGURED_TARGET_DEFAULT_VERSION
	      default_platform_version = true;
#endif
	    }
	  else
	    {
	      vers_string = configured_version;
	      seen_version_min = true;
	    }
	}
      else
	error ("invalid configured Darwin target %qs", configured);
    }
#else
  /* A target that exists only for one platform besides macOS, such as ARM,
     uses that platform when nothing else selects one.  The only watchOS
     architecture of 32 bits, -arch armv7k, selects watchOS, and so does
     arm64_32.  */
  const char *default_os = NULL;
  const char *default_version = NULL;
#ifdef DARWIN_DEFAULT_PLATFORM_OS
  default_os = DARWIN_DEFAULT_PLATFORM_OS;
  default_version = DARWIN_DEFAULT_PLATFORM_VERSION;
#endif
#if DARWIN_ARM
  if (seenArmv7k)
    {
      default_os = "watchos";
      default_version = "2.0";
    }
#elif DARWIN_AARCH64
  if (ilp32)
    {
      default_os = "watchos";
      default_version = "5.0";
    }
#endif
  if (default_os && !platform && !seen_version_min)
    for (const darwin_driver_platform &p : darwin_driver_platforms)
      if (strcmp (p.os, default_os) == 0
	  && p.environment[0] == '\0')
	{
	  platform_vers_string = xstrdup (default_version);
	  default_platform_version = true;
	  platform = &p;
	  break;
	}
#endif

  if (platform)
    {
      /* The linker records the version of the SDK next to the deployment
	 target.  Like Clang, take it from the SDK.  Unlike Clang, the SDK of
	 a simulator selects the simulator for the option of its device
	 platform and for the environment variable, unless the configured
	 triple names the platform.  The device platform cannot
	 link against that SDK anyway, and the tools that link without the
	 compiler options get the platform from SDKROOT.  */
      const char *sdk_dir = isysroot ? isysroot : sysroot;
      if (!sdk_dir)
	{
	  /* The driver resolves the configured sysroot later.  */
	  darwin_sysroot_platform = platform;
	  darwin_sysroot_platform_version = platform_vers_string;
	  darwin_sysroot_default_version = default_platform_version;
	}
      const darwin_driver_platform *simulator = NULL;
      const char *sdk_version
	= sdk_dir ? darwin_read_sdk_settings (sdk_dir, &simulator,
					      strcmp (platform->environment,
						      "macabi") == 0)
		  : NULL;
      if (simulator && !darwin_platform_triple
	  && platform->environment[0] == '\0'
	  && strcmp (simulator->os, platform->os) == 0)
	platform = simulator;
      /* Like the default of Clang, which is the version of the SDK, the
	 default of the target is not above the version of the SDK.  */
      if (default_platform_version && sdk_version
	  && darwin_version_less (sdk_version, platform_vers_string))
	platform_vers_string = sdk_version;

      ++*decoded_options_count;
      *decoded_options = XRESIZEVEC (struct cl_decoded_option,
				     *decoded_options,
				     *decoded_options_count);
      generate_option (platform->opt_index, platform_vers_string, 1, CL_DRIVER,
		       &(*decoded_options)[*decoded_options_count - 1]);

      if (sdk_version != NULL)
	{
	  ++*decoded_options_count;
	  *decoded_options = XRESIZEVEC (struct cl_decoded_option,
					 *decoded_options,
					 *decoded_options_count);
	  generate_option (OPT_target_sdk_version_, sdk_version, 1, CL_DRIVER,
			   &(*decoded_options)[*decoded_options_count - 1]);
	}
    }

  /* We will need to know the macOS version we're trying to build for here
     so that we can figure out the mechanism and source for the sysroot to
     be used.  */
  if (!seen_version_min)
    /* Not set by the User, try to figure it out.  A deployment target of
       another platform says nothing about macOS: use the default of the
       target.  */
    vers_string = platform ? xstrdup (DEF_MIN_OSX_VERSION)
			       : darwin_default_min_version ();

  /* Create and push a cleaned up version, plus the major version for
     assemblers and other cases that need it.  */
  if (vers_string != NULL)
    {
       ++*decoded_options_count;
       *decoded_options = XRESIZEVEC (struct cl_decoded_option,
				      *decoded_options,
				      *decoded_options_count);
      generate_option (OPT_mmacosx_version_min_, vers_string, 1, CL_DRIVER,
		       &(*decoded_options)[*decoded_options_count - 1]);

      char *asm_major = NULL;
      const char *first_period = strchr(vers_string, '.');
      if (first_period != NULL)
	{
	  const char *second_period = strchr(first_period+1, '.');
	  if (second_period  != NULL)
	    asm_major = xstrndup (vers_string, second_period-vers_string);
	  else
	    asm_major = xstrdup (vers_string);
        }
      /* Else we appear to have a weird macosx version with no major number.
         Punt on this for now.  */
      if (asm_major != NULL)
        {
	  ++*decoded_options_count;
	  *decoded_options = XRESIZEVEC (struct cl_decoded_option,
					 *decoded_options,
					 *decoded_options_count);
	  generate_option (OPT_asm_macosx_version_min_, asm_major, 1, CL_DRIVER,
			  &(*decoded_options)[*decoded_options_count - 1]);
        }
    }

  if (noexport_p)
    {
      ++*decoded_options_count;
      *decoded_options = XRESIZEVEC (struct cl_decoded_option,
				     *decoded_options,
				     *decoded_options_count);
      generate_option (OPT_nodefaultexport, NULL, 1, CL_DRIVER,
		       &(*decoded_options)[*decoded_options_count - 1]);
    }
}
