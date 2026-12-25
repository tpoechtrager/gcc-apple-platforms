/* Test that the availability attribute is evaluated for the iOS version, and
   that the attributes of macOS are ignored on iOS.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=13.0" } */

void old_ios (void) __attribute__((availability(ios,deprecated=12.0)));
void old_macos (void) __attribute__((availability(macos,deprecated=10.9)));
void gone_ios (void) __attribute__((availability(ios,obsoleted=13.0)));
void gone_macos (void) __attribute__((availability(macos,unavailable)));
void new_ios (void) __attribute__((availability(ios,introduced=14.0)));
void ok_ios (void) __attribute__((availability(ios,introduced=9.3,deprecated=14.0)));

void
f (void)
{
  old_ios ();		/* { dg-warning "deprecated" } */
  old_macos ();
  gone_ios ();		/* { dg-error "not available|unavailable" } */
  gone_macos ();
  new_ios ();
  ok_ios ();
}
