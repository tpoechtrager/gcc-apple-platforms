/* Test that optimizing does not enable -fsection-anchors, which this target
   does not support, and so does not warn about it.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */

int a, b;

int f (void)
{
  return a + b;
}
