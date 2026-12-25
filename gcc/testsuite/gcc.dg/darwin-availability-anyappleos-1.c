/* anyAppleOS in the availability attribute on macOS, as Clang 23 reads it.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-mmacosx-version-min=27.0" } */

#define A(...) __attribute__((availability (__VA_ARGS__)))

extern void f1 (void) A (anyAppleOS, unavailable);
extern void f2 (void) A (anyappleos, introduced=26.0, obsoleted=27.0);
extern void f3 (void) A (anyAppleOS, introduced=26.0, deprecated=26.0);
/* An attribute for the platform of the target overrides anyAppleOS.  */
extern void f4 (void) A (macos, introduced=10.0) A (anyAppleOS, unavailable);
extern void f5 (void) A (anyAppleOS, unavailable) A (macos, introduced=10.0);
extern void __attribute__((availability (anyAppleOS, unavailable)))
  f6 (void) A (macosx, introduced=10.0);
/* Another platform does not.  */
extern void f7 (void) A (ios, introduced=10.0) A (anyAppleOS, unavailable);

void
use (void)
{
  f1 (); /* { dg-error "'f1' is unavailable" } */
  f2 (); /* { dg-error "'f2' is unavailable" } */
  f3 (); /* { dg-warning "'f3' is deprecated" } */
  f4 ();
  f5 ();
  f6 ();
  f7 (); /* { dg-error "'f7' is unavailable" } */
}

extern void g (void) A (anyAppleOS, introduced=12.0); /* { dg-error "invalid 'anyAppleOS' version" } */
