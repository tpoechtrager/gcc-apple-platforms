/* { dg-do run { target arm*-*-darwin* } } */
/* { dg-options "-fgnu-tm" } */
/* { dg-require-effective-target arm_thumb2_ok } */

/* An abort jumps from libitm back to the transaction.  The jump must work
   when the transaction and the function that aborts it are in different
   instruction sets.  The test needs Thumb-2, which armv6 does not have.  */

#include <stdlib.h>
#include <libitm.h>

int a;

__attribute__ ((transaction_may_cancel_outer, noinline, target ("arm")))
void
cancel_arm (void)
{
  __transaction_cancel [[outer]];
}

__attribute__ ((transaction_may_cancel_outer, noinline, target ("thumb")))
void
cancel_thumb (void)
{
  __transaction_cancel [[outer]];
}

__attribute__ ((noinline, target ("arm")))
void
transaction_arm (void)
{
  a = 1;
  __transaction_atomic [[outer]] {
    a = 2;
    cancel_thumb ();
  }
  if (a != 1)
    abort ();
}

__attribute__ ((noinline, target ("thumb")))
void
transaction_thumb (void)
{
  a = 1;
  __transaction_atomic [[outer]] {
    a = 2;
    cancel_arm ();
  }
  if (a != 1)
    abort ();
}

int
main ()
{
  transaction_arm ();
  transaction_thumb ();
  return 0;
}
