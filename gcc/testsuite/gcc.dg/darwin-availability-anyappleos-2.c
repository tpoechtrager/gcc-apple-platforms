/* Errors of anyAppleOS in the availability attribute, and a platform other
   than macOS.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-mtargetos=ios17.0" } */

#define A(...) __attribute__((availability (__VA_ARGS__)))

extern void f1 (void) A (anyAppleOS, unavailable);
extern void f2 (void) A (ios, introduced=13.0) A (anyAppleOS, unavailable);
extern void f3 (void) A (macos, introduced=10.0) A (anyAppleOS, unavailable);

void
use (void)
{
  f1 (); /* { dg-error "'f1' is unavailable" } */
  f2 ();
  f3 (); /* { dg-error "'f3' is unavailable" } */
}

extern void g (void) A (anyAppleOS, introduced=12.0); /* { dg-error "invalid 'anyAppleOS' version" } */
