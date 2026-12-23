/* Darwin does not define the bits above a _BitInt of more than 32 bits in
   arguments and return values, as Clang does.  */
/* { dg-do run { target { bitint && *-*-darwin* } } } */
/* { dg-options "-O2 -std=c23" } */

__attribute__ ((noipa)) long long
widen_s (_BitInt(33) x)
{
  return x;
}

__attribute__ ((noipa)) long long
widen_u (unsigned _BitInt(47) x)
{
  return x;
}

__attribute__ ((noipa)) long long
whole (long long x)
{
  return x;
}

/* -3 and 42 with other bits above them.  */
volatile long long s = 0x7ffffffe00000000LL | (-3 & 0x1ffffffffLL);
volatile long long u = 0x7fff000000000000LL | 42;

int
main (void)
{
  long long (*pass_s) (long long) = (long long (*) (long long)) widen_s;
  long long (*pass_u) (long long) = (long long (*) (long long)) widen_u;
  _BitInt(33) (*ret_s) (long long) = (_BitInt(33) (*) (long long)) whole;
  unsigned _BitInt(47) (*ret_u) (long long)
    = (unsigned _BitInt(47) (*) (long long)) whole;

  if (pass_s (s) != -3 || pass_u (u) != 42
      || ret_s (s) != -3 || ret_u (u) != 42)
    __builtin_abort ();
  return 0;
}
