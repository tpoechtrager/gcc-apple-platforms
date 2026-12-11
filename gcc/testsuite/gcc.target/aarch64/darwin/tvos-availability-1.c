/* Test that the availability attribute is evaluated for the tvOS version, and
   that the attributes of macOS and iOS are ignored on tvOS.  */
/* { dg-do compile } */
/* { dg-options "-mtvos-version-min=14.0" } */

void old_tvos (void) __attribute__((availability(tvos,deprecated=12.0)));
void old_ios (void) __attribute__((availability(ios,deprecated=10.0)));
void gone_tvos (void) __attribute__((availability(tvos,obsoleted=14.0)));
void gone_macos (void) __attribute__((availability(macos,unavailable)));
void new_tvos (void) __attribute__((availability(tvos,introduced=15.0)));
void gone_ios (void) __attribute__((availability(ios,unavailable)));

void
f (void)
{
  old_tvos ();		/* { dg-warning "deprecated" } */
  old_ios ();
  gone_tvos ();		/* { dg-error "not available|unavailable" } */
  gone_macos ();
  new_tvos ();
  gone_ios ();
}
