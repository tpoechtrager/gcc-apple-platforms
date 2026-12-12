// Test that a coroutine that ends with a symmetric transfer after its
// exception handler leaves the SJLJ function context.  The transfer was a
// sibling call that skipped _Unwind_SjLj_Unregister, so an exception thrown
// by the next coroutine found the context of a dead frame.
// { dg-do run }
// { dg-options "-O2 -std=gnu++20" }

#include <coroutine>

extern "C" void abort (void);

struct task
{
  struct promise_type
  {
    std::coroutine_handle<> next = std::noop_coroutine ();
    bool rethrow = false;
    task get_return_object ()
    { return { std::coroutine_handle<promise_type>::from_promise (*this) }; }
    std::suspend_always initial_suspend () noexcept { return {}; }
    struct final_awaiter
    {
      bool await_ready () noexcept { return false; }
      std::coroutine_handle<>
      await_suspend (std::coroutine_handle<promise_type> h) noexcept
      { return h.promise ().next; }
      void await_resume () noexcept {}
    };
    final_awaiter final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { if (rethrow) throw; }
  };
  std::coroutine_handle<promise_type> h;
};

int zero;

// Throws an exception that its own handler swallows, then transfers to the
// coroutine in the promise.
task
first ()
{
  try
    {
      if (zero == 0)
	throw 1;
    }
  catch (int)
    {
    }
  co_return;
}

// Throws an exception to the caller of the transfer.
task
second ()
{
  if (zero == 0)
    throw 2;
  co_return;
}

int
main ()
{
  task a = first ();
  task b = second ();
  a.h.promise ().next = b.h;
  b.h.promise ().rethrow = true;
  try
    {
      a.h.resume ();
    }
  catch (int i)
    {
      if (i != 2)
	abort ();
      return 0;
    }
  abort ();
}
