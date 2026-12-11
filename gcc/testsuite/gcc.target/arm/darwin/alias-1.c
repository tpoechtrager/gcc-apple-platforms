/* Test that aliases are not supported, as on every Mach-O target.  */
/* { dg-do compile } */

void f (void) { }
void g (void) __attribute__ ((alias ("f"))); /* { dg-error "alias" } */
void h (void) __attribute__ ((weak, alias ("f"))); /* { dg-error "alias" } */
