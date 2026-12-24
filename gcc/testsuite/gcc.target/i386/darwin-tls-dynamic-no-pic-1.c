/* Without PIC the pointer to the descriptor of a thread-local variable is
   addressed directly.  */
/* { dg-do compile { target { *-*-darwin* && ia32 } } } */
/* { dg-options "-O2 -mdynamic-no-pic -mmacosx-version-min=10.7" } */

__thread int x;
static __thread int y;
extern __thread int z;

int
f (void)
{
  return x + y++ + z;
}

int *
g (void)
{
  return &x;
}

/* { dg-final { scan-assembler "_x@TLVP, %eax" } } */
/* { dg-final { scan-assembler "_y@TLVP, %eax" } } */
/* { dg-final { scan-assembler "_z@TLVP, %eax" } } */
/* { dg-final { scan-assembler-not "get_pc_thunk" } } */
