extern int call_misaligned (int (*) (void));
extern int check_align (void), via_alloca (void);
int printf (const char *, ...);
int main (void)
{
  int a = call_misaligned (check_align), b = call_misaligned (via_alloca);
  if (a || b) printf ("check_align %d, alloca %d\n", a, b);
  return a || b;
}
