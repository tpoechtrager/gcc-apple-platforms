/* foo comes from libx (dylib ordinal 1). Without foo in libx it is undefined, even though liby has one. */
#include <stdio.h>
int foo (void);
int bar (void);
int main (void)
{
  printf ("%d %d\n", foo (), bar ());
  return 0;
}
