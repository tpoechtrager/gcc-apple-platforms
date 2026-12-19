/* Test that the build makes libgcc_s.1.1.dylib, which a program can link
   with -lgcc_s.1.1.  The link map names the dylibs that the program
   loads.  */
/* { dg-do link } */
/* __emutls_get_address from libgcc_s.1.1.dylib gives the program its reference
   to the dylib.  Native thread-local variables do not, and ld64 drops the
   dylib.  */
/* { dg-options "-O2 -marm -femulated-tls -Wno-emulated-tls -Wl,-map,shared-libgcc-1.map -nodefaultlibs -lgcc_s.1.1 -lSystem" } */
/* The dylib has the minimum version of the build, which may be above the
   default of the test.  */
/* { dg-prune-output "was built for newer iOS version" } */

__thread int t = 1;

int
main (void)
{
  return t - 1;
}

/* { dg-final { scan-file "shared-libgcc-1.map" "libgcc_s\\.1\\.1\\.dylib" } } */
