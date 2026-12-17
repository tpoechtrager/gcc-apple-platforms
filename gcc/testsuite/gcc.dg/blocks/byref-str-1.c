/* A __block pointer variable can be initialized with a string literal.  */
/* { dg-do run } */
/* { dg-require-effective-target blocks_runtime } */

extern void abort (void);
extern int strcmp (const char *, const char *);

int
main (void)
{
  __block const char *message = "HELLO";
  __block char *m2 = 0;
  void (^b) (void) = ^{ m2 = (char *) message; };
  b ();
  if (strcmp (m2, "HELLO") != 0)
    abort ();
  return 0;
}
