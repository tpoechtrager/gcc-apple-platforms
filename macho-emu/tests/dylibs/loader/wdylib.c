/* zfn comes from libz, which is linked weakly: without libz it is 0. */
#include <stdio.h>
int zfn (void);
int main (void)
{
  int (*volatile f) (void) = zfn;
  if (f)
    printf ("%d\n", f ());
  else
    printf ("no zfn\n");
  return 0;
}
