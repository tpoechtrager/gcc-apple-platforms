/* Test that the optimize attribute does not enable section anchors, which
   this target does not support: the compiler crashed.  */
/* { dg-do compile } */
/* { dg-options "-O2 -static" } */

int val;
int *ptr = &val;
float *ptr2 = (float *) &val;

__attribute__ ((optimize ("-fno-strict-aliasing")))
void
typepun (void)
{
  *ptr2 = 0;
}

int
main (void)
{
  *ptr = 1;
  typepun ();
  return *ptr;
}
