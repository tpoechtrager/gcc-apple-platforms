/* One word beyond the end of the data segment and below the stack. */
#include <stdlib.h>
int main(int argc, char **argv)
{
  static char big[100];
  volatile char *p = big;
  (void) argv;
  return p[1 << (20 + argc * 0)] ? 0 : 0;
}
