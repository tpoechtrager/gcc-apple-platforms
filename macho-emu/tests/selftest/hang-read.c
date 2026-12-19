/* --timeout must end a run that waits in a host call: this read blocks until the pipe that feeds
   stdin has data or is closed (selftest.sh keeps the writer open for 20 seconds). */
#include <unistd.h>
int main(void)
{
  char c;
  return read(0, &c, 1) == 1 ? 0 : 3;
}
