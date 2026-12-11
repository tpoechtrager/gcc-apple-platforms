/* Test that the attributes of Mac Catalyst are ignored on iOS.  */
/* { dg-do compile } */
/* { dg-options "-mios-version-min=14.0" } */

void gone_catalyst (void)
  __attribute__((availability(maccatalyst,unavailable)));
void gone_catalyst2 (void)
  __attribute__((availability(macCatalyst,unavailable)));

void
f (void)
{
  gone_catalyst ();
  gone_catalyst2 ();
}
