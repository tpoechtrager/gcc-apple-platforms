// Run C++ thread_local variables with the thread-local variables of Darwin
// in the emulator: dynamic initialization on first use, constructors and
// destructors when a thread ends, and the order of the destructors.
// { dg-do run { target { aarch64*-*-darwin* arm64_32-*-darwin* } } }
// { dg-options "-O2 -pthread" }
// { dg-additional-options "-mios-version-min=15.0" { target { lp64 && { ! darwin_macos } } } }
// { dg-additional-options "-mwatchos-version-min=9.0" { target ilp32 } }

#include <pthread.h>
#include <stdlib.h>

static int log_[16];
static int nlog;

struct S
{
  int v;
  S (int i) : v (i) { log_[nlog++] = i; }
  ~S () { log_[nlog++] = -v; }
};

static int count;
int init () { return ++count; }

thread_local int dyn = init ();
thread_local S first (1);
thread_local S second (2);
thread_local int plain = 3;
thread_local int zero;

static void *
thread (void *)
{
  if (dyn != 2 || plain != 3 || zero != 0)
    abort ();
  dyn += 10;
  if (first.v != 1 || second.v != 2)
    abort ();
  // The objects of this thread exist now.  Count what happens next.
  nlog = 0;
  return 0;
}

int
main ()
{
  if (dyn != 1 || plain != 3 || zero != 0)
    abort ();
  pthread_t t;
  pthread_create (&t, 0, thread, 0);
  pthread_join (t, 0);
  // The thread destroyed its objects in reverse order.
  if (nlog != 2 || log_[0] != -2 || log_[1] != -1)
    abort ();
  if (dyn != 1)
    abort ();
  return 0;
}
