// Test that the build makes libstdc++.6.dylib, which a program prefers
// to libstdc++.a with -Wl,-search_dylibs_first.  The link map names the
// libraries that the program uses.
// { dg-do link }
// The dylib has the minimum version of the build, which may be above the
// default of the test.
// { dg-prune-output "was built for newer iOS version" }
// { dg-options "-O0 -marm -Wl,-search_dylibs_first -Wl,-map,shared-libstdcxx-1.map" }

#include <iostream>

int
main ()
{
  std::cout << "shared";
  return 0;
}

// { dg-final { scan-file "shared-libstdcxx-1.map" "libstdc\\+\\+\\.dylib" } }
