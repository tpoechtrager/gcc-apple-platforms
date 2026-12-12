! { dg-do link { target *-*-darwin* } }
!
! The SDKs of iOS mark system() as unavailable and have no
! crt_externs.h or sys/random.h.  libgfortran has to build and link
! without them, and the SJLJ unwinder of armv6 and armv7 has no
! _Unwind_Backtrace for libbacktrace.
program p
  integer :: stat
  real :: r
  call execute_command_line ('true', exitstat=stat)
  call system ('true')
  call random_seed ()
  call random_number (r)
end program p
