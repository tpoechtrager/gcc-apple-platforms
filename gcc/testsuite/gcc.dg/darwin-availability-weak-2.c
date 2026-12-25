/* "strict" makes a declaration that is newer than the deployment target
   unavailable, as in Clang.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-mmacosx-version-min=12.0" } */

#define S(V) __attribute__((availability (macos, introduced=V, strict)))

extern void newer (void) S (27.0);
extern void older (void) S (10.0);

void
use (void)
{
  older ();
  newer (); /* { dg-error "'newer' is unavailable" } */
}
