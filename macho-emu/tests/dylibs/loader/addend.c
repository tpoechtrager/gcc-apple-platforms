/* Binds with an addend to a weak import: a negative addend (chained imports format 2 holds it as int32_t),
   and both bound to 0 when the dylib lacks the symbol. */
#include <stdio.h>
extern int arr[] __attribute__ ((weak_import));
extern int *get_arr (void) __attribute__ ((weak_import));
int *pp = &arr[4];
int *pm = &arr[-1];
int main (void)
{
  if (get_arr)
    printf ("%d %d\n", pm + 1 == get_arr (), pp - 4 == get_arr ());
  else
    printf ("%s %s\n", pp ? "set" : "null", pm ? "set" : "null");
  return 0;
}
