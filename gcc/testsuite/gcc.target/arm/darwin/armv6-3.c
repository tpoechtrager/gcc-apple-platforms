/* Test that 16-bit Thumb gives an error as an attribute, too.  */
/* { dg-do compile } */
/* { dg-additional-options "-arch armv6" } */

int __attribute__ ((target ("thumb")))
f (int x)
{		/* { dg-error "16-bit Thumb is not supported" } */
  return x + 1;
}
