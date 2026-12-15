/* DWARF unwinding: a forced unwind runs the cleanup handlers of two frames in order.
   Build with -fexceptions. */
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unwind.h>

static jmp_buf jb;
static int order[4], norder;

static void note (int *p)
{
  order[norder++] = *p;
}

static _Unwind_Reason_Code stop (int version, _Unwind_Action actions, _Unwind_Exception_Class cls,
                                 struct _Unwind_Exception *ex, struct _Unwind_Context *ctx, void *arg)
{
  if ((actions & _UA_END_OF_STACK) || _Unwind_GetCFA (ctx) > (uintptr_t) arg)
    longjmp (jb, 1);
  return _URC_NO_REASON;
}

static struct _Unwind_Exception exc;

static void __attribute__ ((noinline)) leaf (void *top)
{
  int c __attribute__ ((cleanup (note))) = 3;
  _Unwind_ForcedUnwind (&exc, stop, top);
  abort ();
}

static void __attribute__ ((noinline)) mid (void *top)
{
  int c __attribute__ ((cleanup (note))) = 2;
  leaf (top);
  abort ();
}

int main (void)
{
  int here;
  if (setjmp (jb) == 0)
    {
      mid (&here);
      abort ();
    }
  printf ("%d %d %d\n", norder, order[0], order[1]);
  return norder == 2 && order[0] == 3 && order[1] == 2 ? 0 : 1;
}
