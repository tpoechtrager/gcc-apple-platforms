/* Run thread-local variables of Darwin in the emulator: initial values,
   zero-initialized variables, static ones, an alignment above 16, a pointer
   into a thread-local variable and the copy of each thread.  */
/* { dg-do run } */
/* { dg-options "-O2 -pthread" } */
/* { dg-additional-options "-mios-version-min=9.0" { target { ! armv7k-*-darwin* } } } */
/* { dg-additional-options "-mwatchos-version-min=2.0" { target armv7k-*-darwin* } } */

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) abort (); } while (0)

__thread int a = 5;
__thread int z;
__thread long arr[4] = { 1, 2, 3 };
__thread char buf[100];
static __thread int st = 7;
__thread double d = 1.5;
__thread int w __attribute__ ((weak)) = 3;
__thread int h __attribute__ ((visibility ("hidden"))) = 9;
__thread int al __attribute__ ((aligned (64))) = 11;
struct big { char c[300]; int x; };
__thread struct big bg = { { 1 }, 77 };
__thread int *volatile ptr;

__attribute__ ((noinline)) static void
check_initial (void)
{
  CHECK (a == 5 && z == 0 && arr[0] == 1 && arr[2] == 3 && arr[3] == 0);
  CHECK (buf[0] == 0 && buf[99] == 0 && st == 7 && d == 1.5);
  CHECK (w == 3 && h == 9 && al == 11 && bg.c[0] == 1 && bg.x == 77);
  CHECK (((unsigned long) &al & 63) == 0);
}

static void *
thread (void *p)
{
  check_initial ();
  a = 100;
  z = 200;
  arr[3] = 44;
  st = 66;
  d = 9.5;
  strcpy (buf, "thread");
  ptr = &z;
  *ptr = 201;
  CHECK (a == 100 && z == 201 && arr[3] == 44 && st == 66 && d == 9.5);
  CHECK (strcmp (buf, "thread") == 0);
  return 0;
}

int
main (void)
{
  pthread_t t;

  check_initial ();
  a++;
  z += 3;
  st++;
  strcpy (buf, "main");
  pthread_create (&t, 0, thread, 0);
  pthread_join (t, 0);
  CHECK (a == 6 && z == 3 && st == 8 && strcmp (buf, "main") == 0);
  return 0;
}
