// P2647 static constexpr variables in constexpr functions of system headers.
// { dg-do run { target c++14 } }
// { dg-options "-pedantic-errors" }
// { dg-require-effective-target tls_runtime }
// { dg-add-options tls }

#include "constexpr-nonlit-sys1.h"

static_assert (sys_static (1) == 2, "");
static_assert (sys_static_template<long> (2) == 3, "");
static_assert (sys_thread_local () == 4, "");

int
main ()
{
  volatile int i = 2;
  if (sys_static (i) != 3 || sys_static_template<int> (i) != 3
      || sys_thread_local () != 4)
    __builtin_abort ();
}
