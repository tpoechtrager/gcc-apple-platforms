/* The availability attribute of the iOS SDK headers uses NA for "not
   available on iOS".  Clang reads introduced=NA as unavailable.  Versions
   that are not strings are an error, not a crash.  The ios clauses only
   apply to the iOS platform, which 32-bit ARM uses by default.  */
/* { dg-do compile { target arm*-*-darwin* } } */

extern int f1 (void) __attribute__ ((availability (ios, introduced=NA)));
extern int f2 (void) __attribute__ ((availability (ios, deprecated=NA))); /* { dg-error "not a valid OS version" } */
extern int f3 (void) __attribute__ ((availability (ios, obsoleted=NA))); /* { dg-error "not a valid OS version" } */

int
g (void)
{
  return f1 (); /* { dg-error "'f1' is unavailable" } */
}
