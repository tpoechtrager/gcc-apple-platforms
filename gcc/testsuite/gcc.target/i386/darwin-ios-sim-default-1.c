/* Test that an executable for the x86_64 iOS Simulator links with the
   default deployment target.  Below 6.0 the linker needs crt1.o for the
   entry point, and recent SDKs have no crt1.o.  The test does nothing for
   other Darwin targets.  */
/* { dg-do link { target x86_64-*-darwin* } } */

#if defined (__x86_64__) && defined (TARGET_OS_SIMULATOR) \
    && defined (__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__) \
    && __ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__ < 60000
#error "default deployment target of the x86_64 iOS Simulator is below 6.0"
#endif

int
main (void)
{
  return 0;
}
