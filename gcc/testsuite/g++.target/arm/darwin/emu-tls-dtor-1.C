// Test that the destructor of a thread_local object with -femulated-tls sees
// the object when a thread ends.  The variables of the thread must be freed
// after the destructors have run, which are registered with
// __cxa_thread_atexit.  The destructor uses the variable by name, as the
// destructors of objects do that refer to other thread_local variables.  It
// aborts if that creates the variable again with its zero value.
// { dg-do run }
// { dg-options "-O2 -femulated-tls -pthread" }
// { dg-additional-options "-mios-version-min=9.0" { target { ! armv7k-*-darwin* } } }
// { dg-additional-options "-mwatchos-version-min=2.0" { target armv7k-*-darwin* } }

#include <pthread.h>
#include <stdlib.h>

static int destroyed;

struct S
{
  int v;
  S (int i) : v (i) {}
  ~S ();
};

thread_local S s (7);

S::~S ()
{
  if (v != 7 || s.v != 7)
    abort ();
  destroyed++;
}

static void *
thread (void *)
{
  if (s.v != 7)
    abort ();
  return 0;
}

int
main ()
{
  pthread_t t;
  pthread_create (&t, 0, thread, 0);
  pthread_join (t, 0);
  if (destroyed != 1)
    abort ();
  return 0;
}
