/* Test that the availability attribute is evaluated for the visionOS version
   under both of its names, and that the attributes of the other platforms are
   ignored.  */
/* { dg-do compile } */
/* { dg-options "-mtargetos=xros2.0" } */

void old_xros (void) __attribute__((availability(xros,deprecated=1.0)));
void old_visionos (void) __attribute__((availability(visionos,deprecated=1.0)));
void old_ios (void) __attribute__((availability(ios,deprecated=10.0)));
void gone_tvos (void) __attribute__((availability(tvos,unavailable)));
void new_xros (void) __attribute__((availability(xros,introduced=3.0)));

void
f (void)
{
  old_xros ();		/* { dg-warning "deprecated" } */
  old_visionos ();	/* { dg-warning "deprecated" } */
  old_ios ();
  gone_tvos ();
  new_xros ();
}
