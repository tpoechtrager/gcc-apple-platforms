// Test that the symmetric transfer at the end of a coroutine with exception
// handlers is not a sibling call: the function context of SJLJ exceptions
// has to be unregistered before the function returns.
// { dg-do compile }
// { dg-options "-O2 -std=gnu++20" }

#include <coroutine>

struct task
{
  struct promise_type
  {
    std::coroutine_handle<> next;
    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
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
    void unhandled_exception () {}
  };
};

extern void f ();

task
g ()
{
  try
    {
      f ();
    }
  catch (int)
    {
    }
  co_return;
}

// { dg-final { scan-assembler "bl\t__Unwind_SjLj_Register" } }
// { dg-final { scan-assembler-not "sibling call" } }
