/* Test that a program links without warnings.  */
/* { dg-do link } */
/* { dg-options "-O2 -marm -nodefaultlibs -lSystem" } */

extern int puts (const char *);
int common __attribute__ ((common));

int
main (void)
{
  puts ("text");
  return common;
}
