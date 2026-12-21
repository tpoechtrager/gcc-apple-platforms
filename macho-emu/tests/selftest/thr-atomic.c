/* Atomic operations from 8 threads that start together: the sums must be exact. A fetch-add, a compare-exchange
   loop, a spin lock around a plain counter, a bit toggled by each thread, and a 64-bit counter (ldrexd on 32-bit
   ARM). ROUNDS (environment) sets the rounds of each thread. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#define NT 8
static long rounds = 100000;
static volatile int go;
static long fetch_add, cas_count, guarded;
static volatile int lock;
static unsigned bits;
static unsigned long long wide __attribute__((aligned(8)));
static void* work(void* arg)
{
  long id = (long) arg;
  while (!__atomic_load_n(&go, __ATOMIC_ACQUIRE))
    ;
  for (long i = 0; i < rounds; i++)
    {
      __atomic_fetch_add(&fetch_add, 1, __ATOMIC_RELAXED);
      long old = __atomic_load_n(&cas_count, __ATOMIC_RELAXED);
      while (!__atomic_compare_exchange_n(&cas_count, &old, old + 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED))
        ;
      while (__atomic_exchange_n(&lock, 1, __ATOMIC_ACQUIRE))
        ;
      guarded++;
      __atomic_store_n(&lock, 0, __ATOMIC_RELEASE);
      __atomic_fetch_xor(&bits, 1u << id, __ATOMIC_ACQ_REL);
      __atomic_fetch_add(&wide, 0x100000001ull, __ATOMIC_SEQ_CST);
    }
  return 0;
}
int main(void)
{
  pthread_t t[NT];
  if (getenv("ROUNDS"))
    rounds = atol(getenv("ROUNDS"));
  for (long i = 0; i < NT; i++)
    if (pthread_create(&t[i], 0, work, (void*) i))
      return 2;
  __atomic_store_n(&go, 1, __ATOMIC_RELEASE);
  for (int i = 0; i < NT; i++)
    pthread_join(t[i], 0);
  long want = rounds * NT;
  unsigned long long wwant = (unsigned long long) want * 0x100000001ull;
  /* a bit is toggled ROUNDS times: set when ROUNDS is odd */
  unsigned bwant = rounds & 1 ? (1u << NT) - 1 : 0;
  printf("fetch_add %ld cas %ld guarded %ld bits %x wide %llx\n", fetch_add, cas_count, guarded, bits, wide);
  return fetch_add == want && cas_count == want && guarded == want && bits == bwant && wide == wwant ? 0 : 1;
}
