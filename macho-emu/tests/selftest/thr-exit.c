/* How the program ends when a thread other than the main one does it. MODE (environment): "fault" reads address 0
   in a thread, "abort" and "exit" call abort and exit(3), "main" ends the main thread with pthread_exit while the
   other threads finish (exit status 0), "mainexit" ends the main thread and then exit(7) comes from the other. */
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static const char* mode = "";
static void* sleeper(void* arg)
{
  (void) arg;
  usleep(1000000); /* longer than the others */
  return 0;
}
static void* worker(void* arg)
{
  (void) arg;
  usleep(20000);
  if (!strcmp(mode, "fault"))
    return (void*) (long) *(volatile int*) 0;
  if (!strcmp(mode, "abort"))
    abort();
  if (!strcmp(mode, "exit"))
    exit(3);
  if (!strcmp(mode, "mainexit"))
    exit(7);
  return 0;
}
int main(void)
{
  pthread_t t, s;
  if (getenv("MODE"))
    mode = getenv("MODE");
  pthread_create(&s, 0, sleeper, 0);
  pthread_create(&t, 0, worker, 0);
  if (!strcmp(mode, "main") || !strcmp(mode, "mainexit"))
    pthread_exit(0);
  pthread_join(t, 0);
  pthread_join(s, 0);
  return 0;
}
