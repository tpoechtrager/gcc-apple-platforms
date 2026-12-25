/* Only 'extern' is accepted before an Objective-C declaration, and only
   before @interface, @protocol and @implementation.  */
/* { dg-do compile } */

extern @class B; /* { dg-error "expected unqualified-id" } */
static @interface A @end /* { dg-error "expected unqualified-id" } */
