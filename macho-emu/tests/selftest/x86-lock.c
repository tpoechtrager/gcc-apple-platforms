/* Threads: lock cmpxchg and xadd between threads, with a spin lock (the x86 counterpart of thr-excl). */
#include <pthread.h>
static volatile int lock, counter, atomics; /* counter belongs to the lock, atomics is only changed atomically */
static void *work(void *arg)
{
  (void) arg;
  for (int i = 0; i < 2000; i++)
    {
      while (__atomic_exchange_n(&lock, 1, __ATOMIC_ACQUIRE))
        ;
      counter++;
      __atomic_store_n(&lock, 0, __ATOMIC_RELEASE);
      __atomic_fetch_add(&atomics, 1, __ATOMIC_SEQ_CST);
    }
  return 0;
}
int main(void)
{
  pthread_t t[3];
  for (int i = 0; i < 3; i++)
    pthread_create(&t[i], 0, work, 0);
  work(0);
  for (int i = 0; i < 3; i++)
    pthread_join(t[i], 0);
  return counter == 8000 && atomics == 8000 ? 0 : 1;
}
