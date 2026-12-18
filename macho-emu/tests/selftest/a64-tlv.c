/* Thread-local variables of arm64 and 32-bit ARM (Darwin descriptors): the alignment of the section is kept, and
   _tlv_atexit runs its functions when a thread ends, last one first, and for the main thread at exit,
   before the atexit handlers. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

extern void _tlv_atexit(void (*)(void*), void*);

static __thread char c = 1;
static __thread char big[100] __attribute__((aligned(256))) = {1};
static __thread int zero;
static int order[8], n;
static int main_dtor_ran;

static void dtor(void* arg) {
  order[n++] = (int)(long)arg;
}

static void* work(void* arg) {
  (void)arg;
  _tlv_atexit(dtor, (void*)1);
  _tlv_atexit(dtor, (void*)2);
  if ((unsigned long)big % 256 || big[0] != 1 || zero || c != 1)
    order[7] = 99;
  return 0;
}

static void main_dtor(void* arg) {
  (void)arg;
  main_dtor_ran = 1;
}

static void at_exit(void) {
  _exit(main_dtor_ran ? 0 : 3);
}

int main(void) {
  pthread_t t;

  if ((unsigned long)big % 256 || big[0] != 1 || zero || c != 1)
    return 1;
  pthread_create(&t, 0, work, 0);
  pthread_join(t, 0);
  if (n != 2 || order[0] != 2 || order[1] != 1 || order[7])
    return 2;
  atexit(at_exit);
  _tlv_atexit(main_dtor, 0);
  return 0;
}
