/* Key destructors at thread exit, as in Apple's libpthread: before a key's destructor runs, the value
   of every key (also of one without a destructor) is NULL, and a destructor that sets its value again
   runs at most 4 times (PTHREAD_DESTRUCTOR_ITERATIONS). */
#include <pthread.h>
#include <stdio.h>
static pthread_key_t plain, with_dtor;
static int errors, calls;
static void dtor(void *v)
{
  /* "plain" was created before this key, so its turn in the round came first. */
  if (pthread_getspecific(plain) != 0) errors |= 1;
  calls++;
  pthread_setspecific(with_dtor, v);
}
static void *work(void *arg)
{
  pthread_setspecific(plain, arg);
  pthread_setspecific(with_dtor, arg);
  return 0;
}
int main(void)
{
  pthread_t t;
  pthread_key_create(&plain, 0);
  pthread_key_create(&with_dtor, dtor);
  pthread_create(&t, 0, work, (void *) 1);
  pthread_join(t, 0);
  if (calls != 4) errors |= 2;
  printf("errors %d calls %d\n", errors, calls);
  return errors;
}
