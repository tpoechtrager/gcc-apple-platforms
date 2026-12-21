/* Stress test of mutexes, condition variables and rwlocks: a ping-pong of two threads, a ring of threads that pass a
   token with broadcast, a bounded queue with producers and consumers, readers and writers of a rwlock, waiters
   released by one broadcast. Every part has a fixed amount of work (ROUNDS scales it) and ends with an exit code
   that names the part that failed. A lost wakeup or a deadlock ends the run with the time limit or exit 122. */
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static int rounds = 2000;

/* --- ping-pong: two threads take turns --- */
static pthread_mutex_t pm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pc = PTHREAD_COND_INITIALIZER;
static int turn, pcount;
static void *pong(void *arg)
{
  int me = (int) (long) arg;
  for (int i = 0; i < rounds; i++)
    {
      pthread_mutex_lock(&pm);
      while (turn != me)
        pthread_cond_wait(&pc, &pm);
      pcount++;
      turn = 1 - me;
      pthread_cond_signal(&pc);
      pthread_mutex_unlock(&pm);
    }
  return 0;
}

/* --- ring: the token goes round 5 threads; the condition variable is shared, so every change is a broadcast --- */
#define RING 5
static pthread_mutex_t rm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t rc = PTHREAD_COND_INITIALIZER;
static int token, hops;
static void *ring(void *arg)
{
  int me = (int) (long) arg;
  for (int i = 0; i < rounds / 4; i++)
    {
      pthread_mutex_lock(&rm);
      while (token != me)
        pthread_cond_wait(&rc, &rm);
      hops++;
      token = (me + 1) % RING;
      pthread_cond_broadcast(&rc);
      pthread_mutex_unlock(&rm);
    }
  return 0;
}

/* --- bounded queue --- */
#define QN 8
#define NP 3
static pthread_mutex_t qm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t qnotfull = PTHREAD_COND_INITIALIZER, qnotempty = PTHREAD_COND_INITIALIZER;
static int q[QN], qhead, qcount;
static long qsum_in, qsum_out;
static void *producer(void *arg)
{
  long id = (long) arg;
  for (int i = 1; i <= rounds; i++)
    {
      long v = id * 1000000L + i;
      pthread_mutex_lock(&qm);
      while (qcount == QN)
        pthread_cond_wait(&qnotfull, &qm);
      q[(qhead + qcount++) % QN] = (int) v;
      qsum_in += v;
      pthread_cond_signal(&qnotempty);
      pthread_mutex_unlock(&qm);
    }
  return 0;
}
static void *consumer(void *arg)
{
  (void) arg;
  for (int i = 0; i < rounds; i++)
    {
      pthread_mutex_lock(&qm);
      while (!qcount)
        pthread_cond_wait(&qnotempty, &qm);
      qsum_out += q[qhead];
      qhead = (qhead + 1) % QN;
      qcount--;
      pthread_cond_signal(&qnotfull);
      pthread_mutex_unlock(&qm);
    }
  return 0;
}

/* --- rwlock: the writers keep a == b, the readers check it; a reader yields inside the lock so that others come in --- */
static pthread_rwlock_t rw = PTHREAD_RWLOCK_INITIALIZER;
static int ra, rb, readers, maxreaders, rbad, wactive, wbad;
static void *reader(void *arg)
{
  (void) arg;
  for (int i = 0; i < rounds / 2; i++)
    {
      pthread_rwlock_rdlock(&rw);
      int n = __atomic_add_fetch(&readers, 1, __ATOMIC_SEQ_CST);
      if (n > maxreaders) maxreaders = n;
      if (wactive) __atomic_add_fetch(&wbad, 1, __ATOMIC_SEQ_CST);
      int a = ra;
      if ((i & 7) == 0) sched_yield();
      if (a != rb || a != ra) __atomic_add_fetch(&rbad, 1, __ATOMIC_SEQ_CST);
      __atomic_sub_fetch(&readers, 1, __ATOMIC_SEQ_CST);
      pthread_rwlock_unlock(&rw);
    }
  return 0;
}
static void *writer(void *arg)
{
  (void) arg;
  for (int i = 0; i < rounds / 4; i++)
    {
      pthread_rwlock_wrlock(&rw);
      if (readers || wactive) __atomic_add_fetch(&wbad, 1, __ATOMIC_SEQ_CST);
      wactive++;
      ra++;
      if ((i & 7) == 0) sched_yield();
      rb++;
      wactive--;
      pthread_rwlock_unlock(&rw);
    }
  return 0;
}

/* --- one broadcast releases all waiters --- */
#define NW 8
static pthread_mutex_t bm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t bc = PTHREAD_COND_INITIALIZER;
static int bwaiting, bgo, breleased;
static void *bwaiter(void *arg)
{
  (void) arg;
  pthread_mutex_lock(&bm);
  bwaiting++;
  while (!bgo)
    pthread_cond_wait(&bc, &bm);
  breleased++;
  pthread_mutex_unlock(&bm);
  return 0;
}

int main(void)
{
  const char *e = getenv("ROUNDS");
  if (e) rounds = atoi(e);

  pthread_t t[16];
  int n = 0;

  pthread_create(&t[0], 0, pong, (void *) 0);
  pthread_create(&t[1], 0, pong, (void *) 1);
  pthread_join(t[0], 0);
  pthread_join(t[1], 0);
  printf("pingpong %d\n", pcount);
  if (pcount != 2 * rounds) return 10;

  for (int i = 0; i < RING; i++) pthread_create(&t[i], 0, ring, (void *) (long) i);
  for (int i = 0; i < RING; i++) pthread_join(t[i], 0);
  printf("ring %d\n", hops);
  if (hops != RING * (rounds / 4)) return 11;

  for (int i = 1; i <= NP; i++) pthread_create(&t[n++], 0, producer, (void *) (long) i);
  for (int i = 0; i < NP; i++) pthread_create(&t[n++], 0, consumer, 0);
  for (int i = 0; i < n; i++) pthread_join(t[i], 0);
  printf("queue %ld %ld\n", qsum_in, qsum_out);
  if (qsum_in != qsum_out || qcount) return 12;

  n = 0;
  for (int i = 0; i < 4; i++) pthread_create(&t[n++], 0, reader, 0);
  for (int i = 0; i < 2; i++) pthread_create(&t[n++], 0, writer, 0);
  for (int i = 0; i < n; i++) pthread_join(t[i], 0);
  printf("rwlock a=%d b=%d maxreaders=%d rbad=%d wbad=%d\n", ra, rb, maxreaders, rbad, wbad);
  if (rbad || wbad || ra != rb || ra != 2 * (rounds / 4)) return 13;
  if (maxreaders < 2) return 14;

  for (int i = 0; i < NW; i++) pthread_create(&t[i], 0, bwaiter, 0);
  for (;;)
    {
      pthread_mutex_lock(&bm);
      int w = bwaiting;
      pthread_mutex_unlock(&bm);
      if (w == NW) break;
      sched_yield();
    }
  struct timespec ts = {0, 20000000};
  nanosleep(&ts, 0);   /* the last waiter has called cond_wait or will see bgo */
  pthread_mutex_lock(&bm);
  bgo = 1;
  pthread_cond_broadcast(&bc);
  pthread_mutex_unlock(&bm);
  for (int i = 0; i < NW; i++) pthread_join(t[i], 0);
  printf("broadcast %d\n", breleased);
  if (breleased != NW) return 15;
  puts("ok");
  return 0;
}
