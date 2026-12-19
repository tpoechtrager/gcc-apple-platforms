// Run std::call_once in code that uses the thread-local variables of Darwin
// (-mios-version-min=9.0).  <mutex> reaches the thread-local variables of
// call_once through functions of libstdc++, so it does not matter which
// kind of thread-local variables the library was built with.  Before, a
// library with emulated thread-local variables defined only
// ___emutls_v._ZSt15__once_callable, and the link of this program failed.
// { dg-do run }
// { dg-options "-O2 -pthread" }
// { dg-additional-options "-mios-version-min=9.0" { target { ! armv7k-*-darwin* } } }
// { dg-additional-options "-mwatchos-version-min=2.0" { target armv7k-*-darwin* } }

#include <mutex>
#include <thread>

static std::once_flag flag;
static int count;

static void
init ()
{
  ++count;
}

static void
thread_func ()
{
  std::call_once (flag, init);
}

int
main ()
{
  std::thread t (thread_func);
  std::call_once (flag, init);
  t.join ();
  std::call_once (flag, init);
  return count != 1;
}
