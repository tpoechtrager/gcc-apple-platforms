/* Test that -pg is an error: iOS has no mcount.  */
/* { dg-do compile } */
/* { dg-options "-O2 -marm -pg" } */
/* { dg-message "profiling is not supported" "" { target *-*-* } 0 } */

void f (void)
{
}
