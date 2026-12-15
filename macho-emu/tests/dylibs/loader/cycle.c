/* libp and libq re-export each other. pmissing is in neither at run time: the search ends, the weak import is 0. */
#include <stdio.h>
int p (void);
int pmissing (void) __attribute__ ((weak_import));
int main (void)
{
  printf ("%d %s\n", p (), pmissing ? "pmissing" : "no pmissing");
  return 0;
}
