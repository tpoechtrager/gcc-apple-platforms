/* The functions of _tlv_atexit run at thread exit as the destructor of the first key, as in dyld, so before the
   destructor of a key that the program creates later. Such a destructor (emutls creates its key lazily) may free
   what a registered function still reads. */
#include <pthread.h>
#include <stdio.h>

extern void _tlv_atexit(void (*)(void*), void*);

static pthread_key_t key;
static int freed, errors, atexit_ran, key_dtor_ran;

static void tlv_fn(void* arg) {
  (void)arg;
  atexit_ran = 1;
  if (freed)
    errors |= 1;  /* the key's destructor ran first */
}

static void key_dtor(void* v) {
  (void)v;
  freed = 1;
  key_dtor_ran = 1;
}

static void* work(void* arg) {
  (void)arg;
  pthread_setspecific(key, (void*)1);
  _tlv_atexit(tlv_fn, 0);
  return 0;
}

int main(void) {
  pthread_t t;

  pthread_key_create(&key, key_dtor);
  pthread_create(&t, 0, work, 0);
  pthread_join(t, 0);
  if (!atexit_ran || !key_dtor_ran)
    errors |= 2;
  printf("errors %d\n", errors);
  return errors;
}
