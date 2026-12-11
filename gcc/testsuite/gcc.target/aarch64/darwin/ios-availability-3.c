/* Test that the attributes of the other platforms that have an availability
   name are ignored on iOS and on the iOS Simulator.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0" } */

void gone_tvos (void) __attribute__((availability(tvos,unavailable)));
void gone_watchos (void) __attribute__((availability(watchos,unavailable)));
void gone_xros (void) __attribute__((availability(xros,unavailable)));
void gone_ios (void) __attribute__((availability(ios,unavailable)));

void
f (void)
{
  gone_tvos ();
  gone_watchos ();
  gone_xros ();
  gone_ios ();		/* { dg-error "not available|unavailable" } */
}
