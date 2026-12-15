/* The exclusive monitor must be cleared by a thread switch: thread A loads exclusively, yields, thread B
   writes the same value to the same word, A's store-exclusive must fail (it must report 1). */
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
static volatile unsigned word = 5;
static volatile int stage, result = -1;
static void *a(void *arg)
{
  (void) arg;
  unsigned v, st;
#if defined(__aarch64__)
  __asm__ volatile("ldxr %w0, [%2]" : "=&r"(v), "+m"(word) : "r"(&word));
  stage = 1;
  while (stage != 2)
    sched_yield();
  __asm__ volatile("stxr %w0, %w1, [%2]" : "=&r"(st) : "r"(v), "r"(&word) : "memory");
#else
  __asm__ volatile("ldrex %0, [%2]" : "=&r"(v), "+m"(word) : "r"(&word));
  stage = 1;
  while (stage != 2)
    sched_yield();
  __asm__ volatile("strex %0, %1, [%2]" : "=&r"(st) : "r"(v), "r"(&word) : "memory");
#endif
  result = st;
  return 0;
}
static void *b(void *arg)
{
  (void) arg;
  while (stage != 1)
    sched_yield();
  word = 5;
  stage = 2;
  return 0;
}
int main(void)
{
  pthread_t x, y;
  pthread_create(&x, 0, a, 0);
  pthread_create(&y, 0, b, 0);
  pthread_join(x, 0);
  pthread_join(y, 0);
  printf("store-exclusive status %d\n", result);
  return result == 1 ? 0 : 1;
}
