/* Test that the availability attribute of macOS is still evaluated for macOS,
   and that the attributes of iOS are ignored there.  */
/* { dg-do compile } */
/* { dg-options "-mmacosx-version-min=12.0" } */

void old_macos (void) __attribute__((availability(macos,deprecated=10.9)));
void old_ios (void) __attribute__((availability(ios,deprecated=3.0)));
void gone_ios (void) __attribute__((availability(ios,unavailable)));

void
f (void)
{
  old_macos ();		/* { dg-warning "deprecated" } */
  old_ios ();
  gone_ios ();
}
