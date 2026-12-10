/* Test that the availability attributes of iOS and of Mac Catalyst, under
   both spellings, are evaluated for Mac Catalyst, and that the ones of macOS
   and tvOS are ignored.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=ios14.0-macabi" } */

void old_ios (void) __attribute__((availability(ios,deprecated=12.0)));
void old_catalyst (void)
  __attribute__((availability(maccatalyst,deprecated=12.0)));
void old_catalyst2 (void)
  __attribute__((availability(macCatalyst,deprecated=12.0)));
void old_macos (void) __attribute__((availability(macos,deprecated=10.9)));
void gone_tvos (void) __attribute__((availability(tvos,unavailable)));

void
f (void)
{
  old_ios ();		/* { dg-warning "deprecated" } */
  old_catalyst ();	/* { dg-warning "deprecated" } */
  old_catalyst2 ();	/* { dg-warning "deprecated" } */
  old_macos ();
  gone_tvos ();
}
