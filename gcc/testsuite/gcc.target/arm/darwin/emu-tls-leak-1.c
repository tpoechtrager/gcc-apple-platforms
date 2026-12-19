/* The array and the variables of a thread that uses an emulated thread-local
   variable must be freed when the thread ends.  Apple's libpthread sets the
   value of every key to NULL before it calls the destructor of the key, also
   for a key without a destructor, so emutls_destroy cannot keep its state in
   the value of a second key.  */
/* { dg-do run } */
/* { dg-options "-O2 -femulated-tls -pthread" } */
/* { dg-additional-options "-mios-version-min=9.0" { target { ! armv7k-*-darwin* } } } */
/* { dg-additional-options "-mwatchos-version-min=2.0" { target armv7k-*-darwin* } } */

#include <malloc/malloc.h>
#include <pthread.h>
#include <stdlib.h>

#define THREADS 200

__thread int a = 5;
__thread char buf[100];

static size_t
in_use (void)
{
  malloc_statistics_t s;
  malloc_zone_statistics (NULL, &s);
  return s.size_in_use;
}

static void *
thread (void *p)
{
  a++;
  buf[1] = 1;
  return 0;
}

int
main (void)
{
  pthread_t t;
  size_t before, after;
  int i;

  /* The first thread sets up the key of emutls and the mutex.  */
  pthread_create (&t, 0, thread, 0);
  pthread_join (t, 0);

  before = in_use ();
  for (i = 0; i < THREADS; i++)
    {
      pthread_create (&t, 0, thread, 0);
      pthread_join (t, 0);
    }
  after = in_use ();

  /* A leaked thread costs at least 33 pointers for the array and the
     variables, 26000 bytes or more for all threads.  */
  if (after > before && after - before > 4096)
    abort ();
  return 0;
}
