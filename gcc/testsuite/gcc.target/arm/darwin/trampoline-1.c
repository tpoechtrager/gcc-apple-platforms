/* Test that -ftrampoline-impl=stack is an error for the address of a nested
   function that needs a trampoline, as iOS runs no code from writable memory,
   and that a nested function that is only called is fine.  */
/* { dg-do compile } */
/* { dg-options "-O1 -ftrampoline-impl=stack" } */

extern void take (int (*) (void));

int
direct (int x)
{
  int inner (void) { return x + 1; }
  return inner ();
}

void
address (int x) /* { dg-message "sorry, unimplemented: trampolines for nested functions" } */
{
  int inner (void) { return x + 1; }
  take (inner);
}
