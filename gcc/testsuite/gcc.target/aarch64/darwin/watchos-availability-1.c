/* Test that the availability attribute is evaluated for the watchOS version,
   and that the attributes of macOS and iOS are ignored on watchOS.  */
/* { dg-do compile } */
/* { dg-options "-mwatchos-version-min=10.0" } */

void old_watchos (void) __attribute__((availability(watchos,deprecated=9.0)));
void old_ios (void) __attribute__((availability(ios,deprecated=10.0)));
void gone_watchos (void) __attribute__((availability(watchos,obsoleted=10.0)));
void gone_macos (void) __attribute__((availability(macos,unavailable)));
void new_watchos (void) __attribute__((availability(watchos,introduced=11.0)));
void gone_ios (void) __attribute__((availability(ios,unavailable)));

void
f (void)
{
  old_watchos ();		/* { dg-warning "deprecated" } */
  old_ios ();
  gone_watchos ();		/* { dg-error "not available|unavailable" } */
  gone_macos ();
  new_watchos ();
  gone_ios ();
}
