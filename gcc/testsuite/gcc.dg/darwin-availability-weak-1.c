/* A function or variable that is newer than the deployment target is a weak
   import, as in Clang; a definition of it never becomes weak.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-O2 -mmacosx-version-min=12.0" } */

#define A __attribute__((availability (macos, introduced=27.0)))
#define OLD __attribute__((availability (macos, introduced=10.0)))

extern void newer (void) A;
extern void older (void) OLD;
extern int newer_var A;
extern void again (void) A;
extern void again (void);

extern void declared (void) A;
void declared (void) {}
A void defined (void) {}
extern int declared_var A;
int declared_var = 1;
A int defined_var = 2;
static void local (void) A;
static void local (void) {}

void
use (void)
{
  /* The tests of the addresses have to stay.  */
  if (&newer)
    newer ();
  if (&newer_var)
    newer_var++;
  older ();
  again ();
  declared ();
  defined ();
  local ();
  declared_var++;
  defined_var++;
}

/* { dg-final { scan-assembler "weak_reference _newer\\M" } } */
/* { dg-final { scan-assembler "weak_reference _newer_var\\M" } } */
/* { dg-final { scan-assembler "weak_reference _again\\M" } } */
/* { dg-final { scan-assembler "_newer@GOTPCREL" { target i?86-*-darwin* x86_64-*-darwin* } } } */
/* { dg-final { scan-assembler-not "weak_reference _older" } } */
/* { dg-final { scan-assembler-not "weak_reference _declared" } } */
/* { dg-final { scan-assembler-not "weak_reference _defined" } } */
/* { dg-final { scan-assembler-not "weak_definition" } } */
