/* Many threads alive at once (N, default 1000): each one has its own stack, errno and key value, none of them ends
   before all have started, then all are joined. A second round starts N threads again (the slots are reused). With LIMIT=1
   (64-bit programs) the 4096th thread of the process fails with EAGAIN. */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t c = PTHREAD_COND_INITIALIZER, c_started = PTHREAD_COND_INITIALIZER;
static long want;
static pthread_key_t key;
static int started, go;
static pthread_t *self;
static char **stack_addr;
static int *bad;

static void *work(void *arg)
{
  long id = (long) arg;
  char local[512];
  memset(local, (int) id, sizeof local);
  errno = (int) (id % 100) + 1;
  pthread_setspecific(key, (void *) (id + 1000));
  stack_addr[id] = local;
  self[id] = pthread_self();
  pthread_mutex_lock(&m);
  if (++started == want)
    pthread_cond_signal(&c_started);
  while (!go)
    pthread_cond_wait(&c, &m);
  pthread_mutex_unlock(&m);
  /* everything is still ours after the wait, while the other threads ran */
  if (errno != (int) (id % 100) + 1 || pthread_getspecific(key) != (void *) (id + 1000) || local[511] != (char) id ||
      !pthread_equal(self[id], pthread_self()))
    bad[id] = 1;
  return (void *) (id * 3);
}

static int round_of(long n, int round)
{
  pthread_t *t = malloc(n * sizeof *t);
  self = malloc(n * sizeof *self);
  stack_addr = malloc(n * sizeof *stack_addr);
  bad = calloc(n, sizeof *bad);
  started = go = 0;
  want = n;
  for (long i = 0; i < n; i++) {
    int e = pthread_create(&t[i], 0, work, (void *) i);
    if (e) {
      printf("round %d: pthread_create %ld failed with %d\n", round, i, e);
      return 1;
    }
  }
  pthread_mutex_lock(&m);
  while (started < n)
    pthread_cond_wait(&c_started, &m);
  go = 1;
  pthread_cond_broadcast(&c);
  pthread_mutex_unlock(&m);
  for (long i = 0; i < n; i++) {
    void *r;
    if (pthread_join(t[i], &r) || r != (void *) (i * 3) || bad[i]) {
      printf("round %d: thread %ld: result %p, bad %d\n", round, i, r, bad[i]);
      return 2;
    }
  }
  for (long i = 0; i < n; i++)
    for (long j = i + 1; j < n && j < i + 3; j++)
      if (self[i] == self[j] || (stack_addr[i] <= stack_addr[j] + 512 && stack_addr[j] <= stack_addr[i] + 512)) {
        printf("round %d: threads %ld and %ld share an id or a stack\n", round, i, j);
        return 3;
      }
  free(t);
  free(self);
  free(stack_addr);
  free(bad);
  return 0;
}

static void *park(void *arg)
{
  (void) arg;
  pthread_mutex_lock(&m);
  while (!go)
    pthread_cond_wait(&c, &m);
  pthread_mutex_unlock(&m);
  return 0;
}

int main(void)
{
  const char *e = getenv("N");
  long n = e ? atol(e) : 1000;
  int r;
  pthread_key_create(&key, 0);
  if ((r = round_of(n, 1)) || (r = round_of(n, 2)))
    return r;
  if (getenv("LIMIT")) { /* 64-bit programs: 4095 threads besides the main thread, then EAGAIN */
    static pthread_t t[5000];
    int made = 0, err = 0;
    go = 0;
    while (made < 5000 && !(err = pthread_create(&t[made], 0, park, 0)))
      made++;
    pthread_mutex_lock(&m);
    go = 1;
    pthread_cond_broadcast(&c);
    pthread_mutex_unlock(&m);
    for (int i = 0; i < made; i++)
      pthread_join(t[i], 0);
    printf("threads at a time: %d (then error %d)\n", made, err);
    if (made != 4095 || err != EAGAIN)
      return 4;
  }
  printf("thr-live: %ld threads ok\n", n);
  return 0;
}
