/* Two threads wait for each other (ABBA): the loader stops with status 122. */
#include <pthread.h>
#include <stdio.h>
static pthread_mutex_t a = PTHREAD_MUTEX_INITIALIZER, b = PTHREAD_MUTEX_INITIALIZER;
static int step1, step2;
static void *t1(void *x)
{
  (void) x;
  pthread_mutex_lock(&a);
  step1 = 1;
  while (!step2) sched_yield();
  pthread_mutex_lock(&b);
  return 0;
}
int main(void)
{
  pthread_t t;
  pthread_create(&t, 0, t1, 0);
  pthread_mutex_lock(&b);
  step2 = 1;
  while (!step1) sched_yield();
  pthread_mutex_lock(&a);
  puts("not reached");
  return 0;
}
