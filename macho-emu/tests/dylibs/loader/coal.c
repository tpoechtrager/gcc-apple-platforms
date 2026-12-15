/* libweak (loaded first) has a weak coal, libstrong a strong one: dyld binds the strong one everywhere. */
#include <stdio.h>
int call_coal (void);
int main (void)
{
  printf ("%d\n", call_coal ());
  return 0;
}
