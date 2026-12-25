/* Test that -lgcc_s.1.1 finds the libgcc_s.1.1.dylib of the build and that
   -lgcc_s.1 still finds the libgcc_s.1.dylib of the system, which has the
   unwinder for SJLJ exceptions before iOS 5.  The directory of the first one
   must not shadow the second.  */
/* { dg-do link } */
/* { dg-options "-O2 -marm -mios-version-min=4.2 -Wno-emulated-tls -Wl,-map,armv6-shared-1.map -nodefaultlibs -lgcc_s.1.1 -lgcc_s.1 -lSystem" } */
/* The dylib has the minimum version of the build, which may be above the
   default of the test.  */
/* { dg-prune-output "was built for newer iOS version" } */

extern void _Unwind_SjLj_Register (void *);

__thread int t = 1;

int
main (void)
{
  _Unwind_SjLj_Register (0);
  return t - 1;
}

/* { dg-final { scan-file "armv6-shared-1.map" "libgcc_s\\.1\\.1\\.dylib" } } */
/* { dg-final { scan-file "armv6-shared-1.map" "/usr/lib/libgcc_s\\.1\\.dylib" } } */
