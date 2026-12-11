/* Test that the address of a nested function that needs a trampoline is made
   with the calls of libgcc, and that nothing is written to the stack.  */
/* { dg-do compile } */
/* { dg-options "-O1" } */
/* { dg-final { scan-assembler "___gcc_nested_func_ptr_created" } } */
/* { dg-final { scan-assembler "___gcc_nested_func_ptr_deleted" } } */

extern void take (int (*) (void));

void
address (int x)
{
  int inner (void) { return x + 1; }
  take (inner);
}
