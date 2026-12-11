// Test that a program for armv6 with exceptions links the shared libstdc++
// and the libgcc_s.1.dylib of the system, which has the unwinder for SJLJ
// exceptions, but not the libgcc_s.1.1.dylib of the build.
// { dg-do link }
// { dg-options "-O0 -marm -mios-version-min=4.2 -Wl,-search_dylibs_first -Wl,-map,armv6-shared-1.map" }
// { dg-prune-output "was built for newer iOS version" }

#include <stdexcept>

int
main ()
{
  try
    {
      throw std::runtime_error ("x");
    }
  catch (const std::exception &)
    {
      return 0;
    }
  return 1;
}

// { dg-final { scan-file "armv6-shared-1.map" "libstdc\\+\\+\\.dylib" } }
// { dg-final { scan-file "armv6-shared-1.map" "/usr/lib/libgcc_s\\.1\\.dylib" } }
// { dg-final { scan-file-not "armv6-shared-1.map" "libgcc_s\\.1\\.1\\.dylib" } }
