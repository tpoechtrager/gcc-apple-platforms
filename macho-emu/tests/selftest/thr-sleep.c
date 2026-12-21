/* Sleeping and timed waits. With green threads they run on a virtual clock, where a long sleep costs no time;
   with real threads the sleep takes its time, so the test is told (REAL=1) to sleep one second. */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t c = PTHREAD_COND_INITIALIZER;
static int order[3], n;
static void *sl(void *arg)
{
  long id = (long) arg;
  usleep(id == 1 ? 300000 : id == 2 ? 100000 : 200000);   /* 2 first, then 3, then 1 */
  pthread_mutex_lock(&m);
  order[n++] = (int) id;
  pthread_mutex_unlock(&m);
  return 0;
}
int main(void)
{
  pthread_t t[3];
  for (long i = 1; i <= 3; i++)
    pthread_create(&t[i - 1], 0, sl, (void *) i);
  for (int i = 0; i < 3; i++)
    pthread_join(t[i], 0);
  printf("order %d %d %d\n", order[0], order[1], order[2]);
  if (order[0] != 2 || order[1] != 3 || order[2] != 1) return 1;
  struct timespec ts = { 0, 50000000 };
  nanosleep(&ts, 0);
  sleep(getenv("REAL") ? 1 : 3600); /* 3600 returns at once on the virtual clock */
  struct timespec rel;
  struct timeval tv;
  gettimeofday(&tv, 0);
  rel.tv_sec = tv.tv_sec;
  rel.tv_nsec = tv.tv_usec * 1000 + 20000000;
  if (rel.tv_nsec >= 1000000000) { rel.tv_sec++; rel.tv_nsec -= 1000000000; }
  pthread_mutex_lock(&m);
  int r = pthread_cond_timedwait(&c, &m, &rel);   /* nobody signals */
  pthread_mutex_unlock(&m);
  printf("timedwait %d\n", r);
  return r == ETIMEDOUT ? 0 : 2;
}
